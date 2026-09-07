/*
 * Copyright (c) 2016-present The ZLMediaKit project authors. All Rights Reserved.
 *
 * This file is part of ZLMediaKit(https://github.com/ZLMediaKit/ZLMediaKit).
 *
 * Use of this source code is governed by MIT-like license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include "WindowsStdinControl.h"

namespace zlm {

#if defined(_WIN32)

bool WindowsStdinControl::start() {
    if (_thread.joinable()) {
        return false;
    }

    _input = GetStdHandle(STD_INPUT_HANDLE);
    if (_input == nullptr || _input == INVALID_HANDLE_VALUE || GetFileType(_input) != FILE_TYPE_PIPE) {
        _input = INVALID_HANDLE_VALUE;
        return false;
    }

    _stop_event = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!_stop_event) {
        _input = INVALID_HANDLE_VALUE;
        return false;
    }

    _stopping.store(false);
    try {
        _thread = std::thread(&WindowsStdinControl::readLoop, this);
    } catch (...) {
        CloseHandle(_stop_event);
        _stop_event = nullptr;
        _input = INVALID_HANDLE_VALUE;
        return false;
    }
    return true;
}

void WindowsStdinControl::stop() {
    _stopping.store(true);
    if (_stop_event) {
        SetEvent(_stop_event);
    }
    if (_before_stop) {
        _before_stop();
    }
    if (!_thread.joinable()) {
        if (_stop_event) {
            CloseHandle(_stop_event);
            _stop_event = nullptr;
        }
        return;
    }

    // Keep cancellation as a defense for an already available read; the event and
    // PeekNamedPipe below prevent a new blocking ReadFile from racing with stop.
    CancelSynchronousIo(_thread.native_handle());
    _thread.join();
    CloseHandle(_stop_event);
    _stop_event = nullptr;
    _input = INVALID_HANDLE_VALUE;
}

void WindowsStdinControl::readLoop() {
    StdinCommandParser parser;
    unsigned char buffer[256];
    while (!_stopping.load()) {
        if (_before_read) {
            _before_read();
        }
        if (_stopping.load()) {
            return;
        }

        // The inherited stdin pipe has one reader. Only request bytes reported
        // available, so stop cannot race into a new blocking ReadFile.
        DWORD bytes_available = 0;
        if (!PeekNamedPipe(_input, nullptr, 0, nullptr, &bytes_available, nullptr)) {
            return;
        }
        if (bytes_available == 0) {
            if (WaitForSingleObject(_stop_event, 50) != WAIT_TIMEOUT) {
                return;
            }
            continue;
        }

        const DWORD buffer_size = static_cast<DWORD>(sizeof(buffer));
        const DWORD read_size = bytes_available < buffer_size ? bytes_available : buffer_size;
        DWORD bytes_read = 0;
        if (!ReadFile(_input, buffer, read_size, &bytes_read, nullptr) || bytes_read == 0) {
            return;
        }
        for (DWORD index = 0; index < bytes_read; ++index) {
            if (parser.consume(buffer[index])) {
                if (!_stopping.load() && _on_shutdown) {
                    _on_shutdown();
                }
                return;
            }
        }
    }
}

#endif // defined(_WIN32)

} // namespace zlm
