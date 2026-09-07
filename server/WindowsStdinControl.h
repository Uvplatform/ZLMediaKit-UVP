/*
 * Copyright (c) 2016-present The ZLMediaKit project authors. All Rights Reserved.
 *
 * This file is part of ZLMediaKit(https://github.com/ZLMediaKit/ZLMediaKit).
 *
 * Use of this source code is governed by MIT-like license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef SERVER_WINDOWS_STDIN_CONTROL_H_
#define SERVER_WINDOWS_STDIN_CONTROL_H_

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#endif

#include <atomic>
#include <cstddef>
#include <functional>
#include <thread>

#include "Thread/semaphore.h"
#include "Util/CMD.h"

#if defined(_WIN32)
#include <windows.h>
#endif

namespace zlm {

class StdinCommandParser {
public:
    enum { kMaxFrameBytes = 64 };

    bool consume(unsigned char byte) {
        if (_discarding) {
            if (byte == '\n') {
                reset();
            }
            return false;
        }

        if (_frame_length == kMaxFrameBytes) {
            _discarding = true;
            if (byte == '\n') {
                reset();
            }
            return false;
        }

        ++_frame_length;
        if (_frame_length <= kCommandLength && byte != commandByte(_frame_length - 1)) {
            _command_matches = false;
        }

        const bool valid = byte == '\n' && _command_matches &&
                           ((_frame_length == kCommandLength + 1 && _previous != '\r') ||
                            (_frame_length == kCommandLength + 2 && _previous == '\r'));
        _previous = byte;
        if (byte == '\n') {
            reset();
        }
        return valid;
    }

private:
    static unsigned char commandByte(size_t index) {
        static const unsigned char command[] = {'s', 'h', 'u', 't', 'd', 'o', 'w', 'n'};
        return command[index];
    }

    void reset() {
        _frame_length = 0;
        _command_matches = true;
        _previous = 0;
        _discarding = false;
    }

    enum { kCommandLength = 8 };
    size_t _frame_length = 0;
    bool _command_matches = true;
    unsigned char _previous = 0;
    bool _discarding = false;
};

class ShutdownLatch {
public:
    explicit ShutdownLatch(toolkit::semaphore &semaphore) : _semaphore(semaphore), _posted(false) {}

    bool request() {
        if (_posted.exchange(true)) {
            return false;
        }
        _semaphore.post();
        return true;
    }

private:
    toolkit::semaphore &_semaphore;
    std::atomic<bool> _posted;
};

inline void RegisterWindowsStdinControlOption(toolkit::OptionParser &parser) {
#if defined(_WIN32)
    parser << toolkit::Option(0, "uvp-stdin-control", toolkit::Option::ArgNone, nullptr, false,
                              "启用受限标准输入优雅停止控制", nullptr);
#else
    (void)parser;
#endif
}

#if defined(_WIN32)
class WindowsStdinControl {
public:
    using ShutdownCallback = std::function<void()>;
    // These hooks are used by the Windows regression test to fence lifecycle edges.
    using BeforeReadCallback = std::function<void()>;
    using BeforeStopCallback = std::function<void()>;

    explicit WindowsStdinControl(const ShutdownCallback &on_shutdown,
                                 const BeforeReadCallback &before_read = nullptr,
                                 const BeforeStopCallback &before_stop = nullptr)
        : _on_shutdown(on_shutdown), _before_read(before_read), _before_stop(before_stop), _stopping(false),
          _input(INVALID_HANDLE_VALUE), _stop_event(nullptr) {}

    ~WindowsStdinControl() {
        stop();
    }

    bool start();
    void stop();

private:
    void readLoop();

    ShutdownCallback _on_shutdown;
    BeforeReadCallback _before_read;
    BeforeStopCallback _before_stop;
    std::atomic<bool> _stopping;
    HANDLE _input;
    HANDLE _stop_event;
    std::thread _thread;
};

#endif // defined(_WIN32)

} // namespace zlm

#endif // SERVER_WINDOWS_STDIN_CONTROL_H_
