#pragma once

namespace utils {

class fd_guard {
public:
  explicit fd_guard(int fd) noexcept;
  ~fd_guard() noexcept;

  fd_guard(fd_guard&&) noexcept;
  fd_guard& operator=(fd_guard&&) noexcept;

  operator bool() const noexcept {
    return m_fd >= 0;
  }

  int get() const noexcept {
    return m_fd;
  }

  void release() noexcept {
    m_fd = -1;
  }

  void close() noexcept;

private:
  int m_fd{-1};
};

} // namespace utils