#pragma once

#include "ikcp.h"

#include <chrono>
#include <csignal>

constexpr IUINT32 PollTimeoutMs = 10;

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
