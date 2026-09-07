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
#include <memory>
#include <sstream>
#include <string>
#include <thread>

#include "../server/WindowsStdinControl.h"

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

int main() {
    test_valid_frames_and_boundaries();
    test_invalid_frames_are_discarded_without_echo();
    test_repeated_stop_posts_once();
    test_windows_option_registration();
    return 0;
}
