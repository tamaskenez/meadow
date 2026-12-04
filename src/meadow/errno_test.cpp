#include "meadow/errno.h"

#include <gtest/gtest.h>

#include <cerrno>

TEST(test_errno, strerrno_or_int)
{
    EXPECT_EQ(strerrno_or_int(ENXIO), "ENXIO");
    EXPECT_EQ(strerrno_or_int(12345), "12345");
}

TEST(test_errno, strerrno_or_int_more_values)
{
    EXPECT_EQ(strerrno_or_int(EPERM), "EPERM");
    EXPECT_EQ(strerrno_or_int(ENOENT), "ENOENT");
    EXPECT_EQ(strerrno_or_int(EINVAL), "EINVAL");
    EXPECT_EQ(strerrno_or_int(EAGAIN), "EAGAIN");
    EXPECT_EQ(strerrno_or_int(EXDEV), "EXDEV");
    EXPECT_EQ(strerrno_or_int(EOPNOTSUPP), "EOPNOTSUPP");

    // Not errors, or not errno values: printed as numbers.
    EXPECT_EQ(strerrno_or_int(0), "0");
    EXPECT_EQ(strerrno_or_int(-1), "-1");
}

TEST(test_errno, strerrno_or_int_aliases)
{
    // These are distinct values on some platforms and aliases on others.
    EXPECT_EQ(strerrno_or_int(EWOULDBLOCK), EWOULDBLOCK == EAGAIN ? "EAGAIN" : "EWOULDBLOCK");
    EXPECT_EQ(strerrno_or_int(ENOTSUP), ENOTSUP == EOPNOTSUPP ? "EOPNOTSUPP" : "ENOTSUP");
}
