#include "fd_guard.h"

#include <unistd.h>

namespace utils {

fd_guard::fd_guard(int fd) noexcept
    : m_fd(fd) {
}

fd_guard::~fd_guard() noexcept {
  close();
}

fd_guard::fd_guard(fd_guard&& other) noexcept
    : m_fd(other.m_fd) {
  other.release();
}

fd_guard& fd_guard::operator=(fd_guard&& other) noexcept {
  if(this == &other) {
    return *this;
  }
  close();

  m_fd = other.m_fd;
  other.release();
  return *this;
}

void fd_guard::close() noexcept {
  if(m_fd >= 0) {
    ::close(m_fd);
  }
  release();
}

} // namespace utils