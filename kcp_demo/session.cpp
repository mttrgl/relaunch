#include "session.h"
#include "common.h"

#include <unistd.h>

auto kcp_now_ms() -> IUINT32 {
    using std::chrono::duration;
    using std::chrono::duration_cast;
    using std::chrono::milliseconds;
    using std::chrono::steady_clock;

    auto now = duration_cast<milliseconds>(steady_clock::now().time_since_epoch());
    return static_cast<IUINT32>(now.count());
}

int kcp_output(const char* buf, int len, ikcpcb* kcp, void* user) {
    auto session = static_cast<Session*>(user);
    auto peer = session->Peer();
    auto n = ::sendto(session->Fd(), buf, static_cast<size_t>(len), 0, (const sockaddr*)&peer, sizeof(peer));
    if(n < 0) {
        return -1;
    }
    return static_cast<int>(n);
}

Session::Session() {
}

Session::~Session() {
    if(m_kcp) {
        ikcp_release(m_kcp);
        m_kcp = nullptr;
    }
}

bool Session::Init(SocketPtr sock, IUINT32 conv) {
    m_conv = conv;
    m_socket = std::move(sock);

    m_kcp = ikcp_create(conv, this);
    if(m_kcp == nullptr) {
        return false;
    }

    ikcp_setoutput(m_kcp, kcp_output);
    ikcp_setmtu(m_kcp, 1400);
    ikcp_wndsize(m_kcp, 128, 128);
    ikcp_nodelay(m_kcp, /*nodelay=*/0, /*interval=*/10, /*resend=*/0, /*nc=*/0);

    return true;
}

void Session::Update(IUINT32 now_ms) {
    ikcp_update(m_kcp, now_ms);
}

int Session::Input(const char* data, size_t len) {
    m_last_recv_ms = kcp_now_ms();
    return ikcp_input(m_kcp, data, static_cast<int>(len));
}

int Session::Send(const char* data, size_t len) {
    return ikcp_send(m_kcp, data, static_cast<int>(len));
}

int Session::Recv(char* buf, size_t buf_size) {
    return ikcp_recv(m_kcp, buf, static_cast<int>(buf_size));
}
