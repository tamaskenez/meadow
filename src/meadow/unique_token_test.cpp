#include "meadow/unique_token.h"

#include <gtest/gtest.h>

#include <type_traits>
#include <utility>

static_assert(std::is_nothrow_default_constructible_v<unique_token>);
static_assert(!std::is_copy_constructible_v<unique_token>);
static_assert(!std::is_copy_assignable_v<unique_token>);
static_assert(std::is_nothrow_move_constructible_v<unique_token>);
static_assert(std::is_nothrow_move_assignable_v<unique_token>);
// operator bool is explicit: usable in conditions, but no implicit conversion to bool or int.
static_assert(std::is_constructible_v<bool, unique_token>);
static_assert(!std::is_convertible_v<unique_token, bool>);
static_assert(!std::is_convertible_v<unique_token, int>);

namespace unique_token_test
{
// The pattern from the comment in unique_token.h: the defaulted move operations move the token.
class Resource
{
public:
    Resource(int id_arg, int* releases_arg)
        : id(id_arg)
        , releases(releases_arg)
    {
    }
    Resource(Resource&&) = default;
    Resource& operator=(Resource&&) = default;
    ~Resource()
    {
        if (token) {
            ++*releases;
        }
    }
    [[nodiscard]] bool owns() const
    {
        return token.valid();
    }

    int id;

private:
    int* releases;
    unique_token token;
};
} // namespace unique_token_test

TEST(unique_token, default_is_valid)
{
    const unique_token t;
    EXPECT_TRUE(t.valid());
    EXPECT_TRUE(t);
    bool in_condition = false;
    if (t) {
        in_condition = true;
    }
    EXPECT_TRUE(in_condition);
    EXPECT_FALSE(!t);
}

TEST(unique_token, invalidate)
{
    unique_token t;
    t.invalidate();
    EXPECT_FALSE(t.valid());
    EXPECT_FALSE(t);
    t.invalidate();
    EXPECT_FALSE(t.valid());
}

TEST(unique_token, move_construct)
{
    unique_token a;
    unique_token b(std::move(a));
    EXPECT_TRUE(b.valid());
    EXPECT_FALSE(a.valid()); // NOLINT(bugprone-use-after-move)

    // Moving from an invalid token gives an invalid token.
    unique_token c(std::move(a)); // NOLINT(bugprone-use-after-move)
    EXPECT_FALSE(c.valid());
    EXPECT_FALSE(a.valid()); // NOLINT(bugprone-use-after-move)
}

TEST(unique_token, move_assign)
{
    unique_token a;
    unique_token b;
    b.invalidate();
    b = std::move(a);
    EXPECT_TRUE(b.valid());
    EXPECT_FALSE(a.valid()); // NOLINT(bugprone-use-after-move)

    // Assigning an invalid token invalidates the target.
    unique_token c;
    c = std::move(a); // NOLINT(bugprone-use-after-move)
    EXPECT_FALSE(c.valid());
    EXPECT_FALSE(a.valid()); // NOLINT(bugprone-use-after-move)
}

TEST(unique_token, self_move_assign_keeps_state)
{
    unique_token t;
    unique_token& alias = t;
    t = std::move(alias);
    EXPECT_TRUE(t.valid());

    t.invalidate();
    t = std::move(alias);
    EXPECT_FALSE(t.valid());
}

TEST(unique_token, resource_pattern_releases_once)
{
    using unique_token_test::Resource;
    int releases = 0;
    {
        Resource a(1, &releases);
        Resource b(std::move(a));
        EXPECT_EQ(b.id, 1);
        EXPECT_TRUE(b.owns());
        EXPECT_FALSE(a.owns()); // NOLINT(bugprone-use-after-move)

        Resource c(2, &releases);
        Resource& c_alias = c;
        c = std::move(c_alias);
        EXPECT_TRUE(c.owns());
    }
    // a was moved out: only b and c release.
    EXPECT_EQ(releases, 2);
}
