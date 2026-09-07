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

    _stopping.store(false);
    try {
        _thread = std::thread(&WindowsStdinControl::readLoop, this);
    } catch (...) {
        _input = INVALID_HANDLE_VALUE;
        return false;
    }
    return true;
}

void WindowsStdinControl::stop() {
    _stopping.store(true);
    if (!_thread.joinable()) {
        return;
    }

    // The reader uses synchronous ReadFile on the inherited anonymous pipe.
    // Cancel it before join; detaching would let the thread call a destroyed this.
    CancelSynchronousIo(_thread.native_handle());
    _thread.join();
    _input = INVALID_HANDLE_VALUE;
}

void WindowsStdinControl::readLoop() {
    StdinCommandParser parser;
    unsigned char buffer[256];
    while (!_stopping.load()) {
        DWORD bytes_read = 0;
        if (!ReadFile(_input, buffer, sizeof(buffer), &bytes_read, nullptr) || bytes_read == 0) {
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
