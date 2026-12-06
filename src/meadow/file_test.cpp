#include "meadow/file.h"

#include <gtest/gtest.h>

namespace
{
fs::path test_file_path(string_view name)
{
    return fs::path(testing::TempDir()) / format("meadow_file_test_{}", name);
}
} // namespace

TEST(file, write_string_to_file_and_read_back)
{
    const auto path = test_file_path("write_read.bin");
    fs::remove(path);

    ASSERT_TRUE(write_string_to_file("hello", path).has_value());
    EXPECT_EQ(fs::file_size(path), 5u);
    EXPECT_EQ(read_file_to_string(path), "hello");

    // Overwrites (truncates) an existing file.
    ASSERT_TRUE(write_string_to_file("hi", path).has_value());
    EXPECT_EQ(read_file_to_string(path), "hi");

    // Empty content.
    ASSERT_TRUE(write_string_to_file("", path).has_value());
    EXPECT_EQ(fs::file_size(path), 0u);
    EXPECT_EQ(read_file_to_string(path), "");

    // Binary content is written as is: embedded zeros, no newline translation.
    const string binary("a\0b\r\nc\n\xff", 8);
    ASSERT_TRUE(write_string_to_file(binary, path).has_value());
    EXPECT_EQ(fs::file_size(path), binary.size());
    EXPECT_EQ(read_file_to_string(path), binary);

    // Only the string_view's range is written.
    const string_view sv = string_view("0123456789").substr(2, 3);
    ASSERT_TRUE(write_string_to_file(sv, path).has_value());
    EXPECT_EQ(read_file_to_string(path), "234");

    EXPECT_TRUE(fs::remove(path));
}

TEST(file, write_string_to_file_errors)
{
    // Missing directory.
    const auto path = fs::path(testing::TempDir()) / "meadow_file_test_no_such_dir" / "x.txt";
    const auto r = write_string_to_file("x", path);
    ASSERT_FALSE(r.has_value());
    EXPECT_NE(r.error().find("Can't open"), string::npos) << r.error();
    EXPECT_NE(r.error().find(path.string()), string::npos) << r.error();
    EXPECT_FALSE(fs::exists(path));

    // A directory can't be written as a file.
    const auto dir_r = write_string_to_file("x", fs::path(testing::TempDir()));
    EXPECT_FALSE(dir_r.has_value());
}
