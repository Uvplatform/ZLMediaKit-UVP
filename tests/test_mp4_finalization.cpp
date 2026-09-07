#include "../src/Record/MP4Finalization.h"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

static int checks = 0;
#define CHECK(value) do { ++checks; if (!(value)) { std::cerr << "MP4 finalization check failed at line " << __LINE__ << std::endl; std::exit(1); } } while (false)

int main() {
    using namespace std::chrono;
    auto &tracker = zlm::MP4Finalization::Instance();
    int recorder = 0;
    tracker.registerRecorder(&recorder);
    CHECK(!tracker.isPending());
    CHECK(!tracker.beginClose());
    CHECK(!tracker.beginHook());
    CHECK(tracker.sealAndWait(milliseconds(0)));

    tracker.enable();
    tracker.registerRecorder(&recorder);
    auto close = tracker.beginClose();
    CHECK(tracker.snapshot().active_recorders == 1);
    CHECK(tracker.snapshot().pending_closes == 1);
    // The recorder must register its close before disappearing; an API stop
    // reply can arrive here while the actual close is still pending.
    tracker.unregisterRecorder(&recorder);
    int racing_recorders[16] = {};
    std::atomic<bool> race_start(false);
    std::atomic<int> admitted(0), rejected(0);
    std::vector<std::thread> racers;
    for (int index = 0; index < 16; ++index) {
        racers.emplace_back([&, index]() {
            while (!race_start.load()) { std::this_thread::yield(); }
            try {
                tracker.registerRecorder(&racing_recorders[index]);
                ++admitted;
                tracker.unregisterRecorder(&racing_recorders[index]);
            } catch (const std::logic_error &) { ++rejected; }
        });
    }
    race_start.store(true);
    CHECK(!tracker.sealAndWait(milliseconds(0)));
    for (auto &racer : racers) { racer.join(); }
    CHECK(admitted.load() + rejected.load() == 16);
    CHECK(tracker.snapshot().active_recorders == 0);
    CHECK(tracker.snapshot().sealed);
    bool refused = false;
    try { tracker.registerRecorder(&recorder); } catch (const std::logic_error &) { refused = true; }
    CHECK(refused);

    std::atomic<bool> done(false);
    bool result = false;
    std::thread waiter([&]() { result = tracker.sealAndWait(seconds(3)); done.store(true); });
    CHECK(!done.load());
    auto hook = tracker.beginHook();
    close->complete(false);
    close.reset();
    CHECK(tracker.snapshot().pending_closes == 0);
    CHECK(tracker.snapshot().pending_hooks == 1);
    CHECK(!done.load());
    // A logical Hook token survives retry copies. Completion does not release
    // the final reference while another asynchronous request still owns it.
    auto retry = hook;
    hook.reset();
    CHECK(!done.load());
    retry->complete(false);
    retry.reset();
    waiter.join();
    CHECK(result);
    CHECK(done.load());
    CHECK(!tracker.isPending());
    CHECK(tracker.sealAndWait(milliseconds(0)));

    // Dropped asynchronous work without an explicit successful completion must
    // become a terminal failure, even when all pending counts reach zero.
    auto abandoned = tracker.beginClose();
    abandoned.reset();
    CHECK(tracker.snapshot().failed);
    CHECK(!tracker.isPending());
    CHECK(!tracker.sealAndWait(milliseconds(0)));
    std::cout << "mp4_finalization PASS checks=" << checks << std::endl;
}
