#ifndef ZLMEDIAKIT_MP4_FINALIZATION_H
#define ZLMEDIAKIT_MP4_FINALIZATION_H

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace zlm {

// MP4Finalization tracks the recorder lifetime and the asynchronous work that
// may outlive it. It is inert until the Windows stdin owner explicitly enables
// it, so ordinary ZLM runs keep their existing lifecycle semantics.
class MP4Finalization {
private:
    enum class LeaseKind { Close, Hook };

    struct Lease {
        Lease(MP4Finalization *owner, LeaseKind kind) : owner(owner), kind(kind) {}

        ~Lease() noexcept {
            const bool completed = finished.exchange(true, std::memory_order_acq_rel);
            if (!completed) {
                owner->recordFailure();
            }
            owner->release(kind);
        }

        MP4Finalization *owner;
        LeaseKind kind;
        std::atomic<bool> finished { false };
    };

public:
    struct Snapshot {
        bool enabled = false;
        bool sealed = false;
        bool failed = false;
        std::size_t active_recorders = 0;
        std::size_t pending_closes = 0;
        std::size_t pending_hooks = 0;
    };

    class Token {
    public:
        Token(const Token &) = delete;
        Token &operator=(const Token &) = delete;

        void complete(bool failed) noexcept {
            if (!lease_) {
                return;
            }
            if (!lease_->finished.exchange(true, std::memory_order_acq_rel) && failed) {
                lease_->owner->recordFailure();
            }
        }

        void fail() noexcept { complete(true); }

    private:
        friend class MP4Finalization;

        explicit Token(std::shared_ptr<Lease> lease) : lease_(std::move(lease)) {}

        std::shared_ptr<Lease> lease_;
    };

    using TokenPtr = std::shared_ptr<Token>;

    static MP4Finalization &Instance() {
        // Pending work may outlive a timed-out shutdown and release tokens
        // while other static subsystems are being destroyed. Keep the mutex
        // and condition variable alive until process teardown by design.
        static MP4Finalization *instance = new MP4Finalization();
        return *instance;
    }

    // Enable must be called before creating recorders in the explicit Windows
    // stdin mode. Enabling is deliberately separate from process startup.
    void enable() noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        enabled_ = true;
    }

    bool enabled() const noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        return enabled_;
    }

    // Registering a recorder and sealing are serialized by the same mutex. A
    // recorder that was admitted before seal remains allowed to finish and to
    // enqueue its close/hook work after seal.
    void registerRecorder(const void *recorder) {
        if (!recorder) {
            throw std::invalid_argument("MP4 recorder pointer is null");
        }
        std::lock_guard<std::mutex> lock(mu_);
        if (!enabled_) {
            return;
        }
        if (sealed_) {
            throw std::logic_error("MP4 finalization is sealed");
        }
        if (!active_recorders_.insert(recorder).second) {
            throw std::logic_error("MP4 recorder already registered");
        }
    }

    void unregisterRecorder(const void *recorder) noexcept {
        if (!recorder) {
            return;
        }
        std::lock_guard<std::mutex> lock(mu_);
        if (!enabled_) {
            return;
        }
        active_recorders_.erase(recorder);
        cv_.notify_all();
    }

    TokenPtr beginClose() { return begin(LeaseKind::Close); }
    TokenPtr beginHook() { return begin(LeaseKind::Hook); }

    // Marks a terminal close or hook failure. The bit is sticky for this
    // enabled process and makes sealAndWait fail even after outstanding work
    // has drained.
    void recordFailure() noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        if (!enabled_) {
            return;
        }
        failed_ = true;
        cv_.notify_all();
    }

    Snapshot snapshot() const noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        Snapshot result;
        result.enabled = enabled_;
        result.sealed = sealed_;
        result.failed = failed_;
        result.active_recorders = active_recorders_.size();
        result.pending_closes = pending_closes_;
        result.pending_hooks = pending_hooks_;
        return result;
    }

    bool isPending() const noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        return !active_recorders_.empty() || pending_closes_ != 0 || pending_hooks_ != 0;
    }

    bool sealAndWait(std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mu_);
        if (!enabled_) {
            return true;
        }
        sealed_ = true;
        const auto drained = [this]() {
            return active_recorders_.empty() && pending_closes_ == 0 && pending_hooks_ == 0;
        };
        if (!drained()) {
            if (timeout <= std::chrono::milliseconds::zero() || !cv_.wait_for(lock, timeout, drained)) {
                return false;
            }
        }
        return !failed_;
    }

private:
    MP4Finalization() = default;

    TokenPtr begin(LeaseKind kind) {
        std::lock_guard<std::mutex> lock(mu_);
        if (!enabled_) {
            return {};
        }
        auto lease = std::make_shared<Lease>(this, kind);
        if (kind == LeaseKind::Close) {
            ++pending_closes_;
        } else {
            ++pending_hooks_;
        }
        // Token's constructor is private; construct it directly so the
        // allocator used by make_shared does not need access to that ctor.
        return TokenPtr(new Token(std::move(lease)));
    }

    void release(LeaseKind kind) noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        if (kind == LeaseKind::Close) {
            if (pending_closes_ != 0) {
                --pending_closes_;
            }
        } else if (pending_hooks_ != 0) {
            --pending_hooks_;
        }
        cv_.notify_all();
    }

    mutable std::mutex mu_;
    std::condition_variable cv_;
    bool enabled_ = false;
    bool sealed_ = false;
    bool failed_ = false;
    std::unordered_set<const void *> active_recorders_;
    std::size_t pending_closes_ = 0;
    std::size_t pending_hooks_ = 0;
};

} // namespace zlm

#endif // ZLMEDIAKIT_MP4_FINALIZATION_H
