#pragma once

#include "ikcp.h"

#include <chrono>
#include <csignal>
#include <system_error>

static auto ignore_signals() -> bool {
    struct sigaction sa{};
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    auto ret = sigaction(SIGPIPE, &sa, nullptr);
    return ret == 0;
}

static auto wait_signals() {
    sigset_t wait;
    sigemptyset(&wait);
    sigaddset(&wait, SIGINT);
    sigaddset(&wait, SIGTERM);
    sigprocmask(SIG_BLOCK, &wait, NULL);

    auto ret{0};
    do {
        int sig{0};
        ret = sigwait(&wait, &sig);
    } while(ret != SIGINT && ret != SIGTERM);
}

static auto kcp_now_ms() -> IUINT32 {
    using std::chrono::duration;
    using std::chrono::duration_cast;
    using std::chrono::milliseconds;
    using std::chrono::steady_clock;

    auto now = duration_cast<milliseconds>(steady_clock::now().time_since_epoch());
    return static_cast<IUINT32>(now.count());
}