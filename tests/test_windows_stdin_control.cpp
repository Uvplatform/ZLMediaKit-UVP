/*
 * Copyright (c) 2016-present The ZLMediaKit project authors. All Rights Reserved.
 *
 * This file is part of ZLMediaKit(https://github.com/ZLMediaKit/ZLMediaKit).
 *
 * Use of this source code is governed by MIT-like license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include <cassert>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#include "../server/WindowsStdinControl.h"

#if defined(_WIN32)
#include "../server/WindowsStdinControl.cpp"
#endif

using toolkit::semaphore;
using zlm::StdinCommandParser;
using zlm::ShutdownLatch;

static size_t feed(StdinCommandParser &parser, const std::string &input) {
    size_t accepted = 0;
    for (unsigned char byte : input) {
        if (parser.consume(byte)) {
            ++accepted;
        }
    }
    return accepted;
}

static void test_valid_frames_and_boundaries() {
    StdinCommandParser parser;

    assert(feed(parser, "shutdown\n") == 1);
    assert(feed(parser, "shutdown\r\n") == 1);
    assert(feed(parser, "shut") == 0);
    assert(feed(parser, "down\r\n") == 1);
    assert(feed(parser, "shutdown") == 0);
    assert(feed(parser, "shutdown\r") == 0);
}

static void test_invalid_frames_are_discarded_without_echo() {
    StdinCommandParser parser;

    assert(feed(parser, "SHUTDOWN\n") == 0);
    assert(feed(parser, "shutdown \n") == 0);
    assert(feed(parser, "shutdown\rX\n") == 0);
    assert(feed(parser, std::string("shutdown\xC2\xA0\n", 11)) == 0);
    assert(feed(parser, "unknown\n") == 0);
    assert(feed(parser, "status") == 0);
    assert(feed(parser, "shutdown\n") == 0);

    std::string overlong(StdinCommandParser::kMaxFrameBytes, 'x');
    overlong += "\nshutdown\n";
    assert(feed(parser, overlong) == 1);
}

static void test_repeated_stop_posts_once() {
    semaphore sem;
    ShutdownLatch latch(sem);
    StdinCommandParser parser;
    size_t requests = 0;
    const std::string repeated = "shutdown\nshutdown\r\n";
    for (unsigned char byte : repeated) {
        if (parser.consume(byte) && latch.request()) {
            ++requests;
        }
    }

    assert(requests == 1);
    assert(sem.wait(100));
    assert(!sem.wait(20));

    semaphore concurrent_sem;
    ShutdownLatch concurrent_latch(concurrent_sem);
    std::atomic<int> winners(0);
    std::thread first([&]() {
        if (concurrent_latch.request()) {
            ++winners;
        }
    });
    std::thread second([&]() {
        if (concurrent_latch.request()) {
            ++winners;
        }
    });
    first.join();
    second.join();
    assert(winners.load() == 1);
    assert(concurrent_sem.wait(100));
    assert(!concurrent_sem.wait(20));
}

static void test_windows_option_registration() {
    toolkit::OptionParser parser;
    zlm::RegisterWindowsStdinControlOption(parser);
    toolkit::mINI args;
    char program[] = "MediaServer";
#if defined(_WIN32)
    char option[] = "--uvp-stdin-control";
    char *argv[] = {program, option};
    parser(args, 2, argv, std::make_shared<std::ostringstream>());
    assert(args.find("uvp-stdin-control") != args.end());
#else
    char *argv[] = {program};
    parser(args, 1, argv, std::make_shared<std::ostringstream>());
    assert(args.find("uvp-stdin-control") == args.end());
#endif
}

#if defined(_WIN32)
static void test_stop_before_read_is_bounded() {
    HANDLE input = INVALID_HANDLE_VALUE;
    HANDLE output = INVALID_HANDLE_VALUE;
    assert(CreatePipe(&input, &output, nullptr, 0));
    HANDLE previous_input = GetStdHandle(STD_INPUT_HANDLE);
    assert(SetStdHandle(STD_INPUT_HANDLE, input));

    std::mutex mutex;
    std::condition_variable condition;
    bool read_reached = false;
    bool release_read = false;
    bool stop_requested = false;
    std::atomic<bool> stop_done(false);
    std::atomic<int> shutdowns(0);

    zlm::WindowsStdinControl control(
        [&]() { ++shutdowns; },
        [&]() {
            std::unique_lock<std::mutex> lock(mutex);
            read_reached = true;
            condition.notify_all();
            condition.wait(lock, [&]() { return release_read; });
        },
        [&]() {
            std::lock_guard<std::mutex> lock(mutex);
            stop_requested = true;
            condition.notify_all();
        });
    assert(control.start());

    {
        std::unique_lock<std::mutex> lock(mutex);
        assert(condition.wait_for(lock, std::chrono::seconds(1), [&]() { return read_reached; }));
    }

    std::thread stopper([&]() {
        control.stop();
        stop_done.store(true);
    });

    bool saw_stop_request = false;
    {
        std::unique_lock<std::mutex> lock(mutex);
        saw_stop_request = condition.wait_for(lock, std::chrono::seconds(1), [&]() { return stop_requested; });
        release_read = true;
    }
    condition.notify_all();

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (!stop_done.load() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
    const bool bounded = stop_done.load();
    if (!bounded) {
        // Close the writer only to let a failed bounded-stop regression clean up.
        CloseHandle(output);
        output = INVALID_HANDLE_VALUE;
    }
    stopper.join();

    assert(saw_stop_request);
    assert(bounded);
    assert(shutdowns.load() == 0);

    assert(SetStdHandle(STD_INPUT_HANDLE, previous_input));
    CloseHandle(input);
    if (output != INVALID_HANDLE_VALUE) {
        CloseHandle(output);
    }
}
#endif

int main() {
    test_valid_frames_and_boundaries();
    test_invalid_frames_are_discarded_without_echo();
    test_repeated_stop_posts_once();
    test_windows_option_registration();
#if defined(_WIN32)
    test_stop_before_read_is_bounded();
#endif
    return 0;
}
