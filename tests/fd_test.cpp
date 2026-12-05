#include "../src/types/fd.h" // Fd

#include <gtest/gtest.h> // TEST, EXPECT_EQ, EXPECT_TRUE, EXPECT_FALSE

#include <fcntl.h>  // fcntl, F_GETFD
#include <unistd.h> // pipe, close

#include <array>
#include <cerrno>  // errno, EBADF
#include <utility> // std::move

namespace
{
    // true if fd refers to an open descriptor in this process
    bool is_open(int fd)
    {
        errno = 0;
        return fcntl(fd, F_GETFD) != -1 || errno != EBADF;
    }

    // a pipe gives two real descriptors without needing sockets.
    // Starts at -1 so a failed pipe() leaves invalid descriptors, not 0 (stdin), which an Fd would close.
    std::array<int, 2> make_pipe()
    {
        std::array<int, 2> fds{-1, -1};
        EXPECT_EQ(pipe(fds.data()), 0);
        return fds;
    }
}

TEST(Fd, DefaultIsInvalid)
{
    Fd fd{};
    EXPECT_FALSE(fd.is_valid());
    EXPECT_EQ(fd.get(), -1);
}

TEST(Fd, DestructorCloses)
{
    auto [r, w] = make_pipe();
    {
        Fd read_end{r};
        Fd write_end{w};
        EXPECT_TRUE(is_open(r));
    }
    EXPECT_FALSE(is_open(r));
    EXPECT_FALSE(is_open(w));
}

TEST(Fd, MoveConstructTransfersOwnership)
{
    auto [r, w] = make_pipe();
    Fd write_end{w};
    {
        Fd a{r};
        Fd b{std::move(a)};
        EXPECT_FALSE(a.is_valid()); // NOLINT(bugprone-use-after-move): checking moved-from state on purpose
        EXPECT_EQ(b.get(), r);
        EXPECT_TRUE(is_open(r));
    }
    EXPECT_FALSE(is_open(r)); // closed exactly once, by b
}

TEST(Fd, MoveAssignClosesOldDescriptor)
{
    auto [r, w] = make_pipe();
    Fd a{r};
    Fd b{w};
    b = std::move(a);
    EXPECT_FALSE(a.is_valid()); // NOLINT(bugprone-use-after-move): checking moved-from state on purpose
    EXPECT_FALSE(is_open(w));   // b's old descriptor closed
    EXPECT_TRUE(is_open(r));
    EXPECT_EQ(b.get(), r);
}

TEST(Fd, ReleaseDoesNotClose)
{
    auto [r, w] = make_pipe();
    Fd write_end{w};
    int raw{};
    {
        Fd a{r};
        raw = a.release();
        EXPECT_FALSE(a.is_valid());
    }
    EXPECT_TRUE(is_open(raw));
    close(raw);
}
