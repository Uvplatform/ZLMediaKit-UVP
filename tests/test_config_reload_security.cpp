/*
 * Copyright (c) 2016-present The ZLMediaKit project authors. All Rights Reserved.
 *
 * This file is part of ZLMediaKit(https://github.com/ZLMediaKit/ZLMediaKit).
 *
 * Use of this source code is governed by MIT-like license that can be found in the
 * LICENSE file in the root of the source tree. All contributing authors may be
 * found in the AUTHORS file in the root of the source tree.
 */

#include <cstdlib>
#include <iostream>

#include "Common/config.h"

namespace {

void expect(bool condition, const char *expression) {
    if (!condition) {
        std::cerr << "test assertion failed: " << expression << std::endl;
        std::abort();
    }
}

} // namespace

#define EXPECT(expression) expect(static_cast<bool>(expression), #expression)

int main() {
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("api.secret"));
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("API.SECRET"));
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("hook.on_publish"));
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("hook.on_server_keepalive"));
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("database.password"));
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("auth.passwd"));
    EXPECT(mediakit::Broadcast::shouldRedactReloadConfig("tls.secret_key"));

    EXPECT(!mediakit::Broadcast::shouldRedactReloadConfig("hook.enable"));
    EXPECT(!mediakit::Broadcast::shouldRedactReloadConfig("hook.timeoutSec"));
    EXPECT(!mediakit::Broadcast::shouldRedactReloadConfig("general.listen_ip"));

    std::cout << "config_reload_security PASS" << std::endl;
    return 0;
}
