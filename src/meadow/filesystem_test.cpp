#include "meadow/filesystem.h"

#include <gtest/gtest.h>

#include <cstdlib>

TEST(filesystem, try_temp_directory_path)
{
    const auto r = try_temp_directory_path();
    ASSERT_TRUE(r.has_value()) << r.error().message();
    EXPECT_FALSE(r->empty());
    EXPECT_TRUE(fs::is_directory(*r));
    EXPECT_EQ(*r, fs::temp_directory_path());
}

#ifndef _WIN32
// On POSIX the temp directory comes from TMPDIR and it must be an existing directory.
TEST(filesystem, try_temp_directory_path_error)
{
    const char* old_tmpdir = getenv("TMPDIR");
    const std::optional<string> saved = old_tmpdir ? std::optional<string>(old_tmpdir) : std::nullopt;

    const auto missing = fs::path(testing::TempDir()) / "meadow_filesystem_test_no_such_dir";
    fs::remove_all(missing);
    ASSERT_EQ(setenv("TMPDIR", missing.c_str(), 1), 0);
    const auto r = try_temp_directory_path();

    if (saved) {
        setenv("TMPDIR", saved->c_str(), 1);
    } else {
        unsetenv("TMPDIR");
    }

    ASSERT_FALSE(r.has_value()) << *r;
    EXPECT_TRUE(r.error());
}
#endif
