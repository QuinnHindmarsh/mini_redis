#pragma once

#include <unistd.h> // close

#include <utility> // std::exchange

// Owns one file descriptor and closes it when destroyed.
// Move-only: two Fd objects owning the same descriptor would close it twice.
class Fd
{
public:
    Fd() = default; // holds nothing (-1)
    explicit Fd(int fd) noexcept : m_fd{fd} {}

    ~Fd() { reset(); }

    Fd(const Fd &other) = delete;            // copy constructor
    Fd &operator=(const Fd &other) = delete; // copy assignment

    // move constructor: take other's descriptor, leave other empty
    Fd(Fd &&other) noexcept : m_fd{std::exchange(other.m_fd, -1)} {}

    // move assignment: close ours, then take other's
    Fd &operator=(Fd &&other) noexcept
    {
        if (this != &other)
        {
            reset(std::exchange(other.m_fd, -1));
        }
        return *this;
    }

    // raw descriptor for system calls (recv, send, accept...). Fd still owns it.
    [[nodiscard]] int get() const noexcept { return m_fd; }

    [[nodiscard]] bool is_valid() const noexcept { return m_fd != -1; }

    // gives up ownership without closing. The caller must close the returned descriptor.
    [[nodiscard]] int release() noexcept { return std::exchange(m_fd, -1); }

    // closes the current descriptor (if any) and takes ownership of new_fd
    void reset(int new_fd = -1) noexcept
    {
        if (m_fd != -1 && m_fd != new_fd)
        {
            ::close(m_fd);
        }
        m_fd = new_fd;
    }

private:
    int m_fd{-1};
};
