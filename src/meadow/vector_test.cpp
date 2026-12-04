#include "meadow/vector.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

TEST(vector, erase_with_back_middle_moves_last_into_place)
{
    std::vector<int> v{1, 2, 3, 4, 5};
    const int* data = v.data();
    erase_with_back(v, v.begin() + 1);
    EXPECT_EQ(v, (std::vector<int>{1, 5, 3, 4}));
    // No reallocation, the other elements stay in place.
    EXPECT_EQ(v.data(), data);
}

TEST(vector, erase_with_back_first_and_last)
{
    std::vector<int> v{1, 2, 3, 4};
    erase_with_back(v, v.begin());
    EXPECT_EQ(v, (std::vector<int>{4, 2, 3}));
    erase_with_back(v, std::prev(v.end()));
    EXPECT_EQ(v, (std::vector<int>{4, 2}));
}

TEST(vector, erase_with_back_single_element)
{
    std::vector<std::string> v{"only"};
    erase_with_back(v, v.begin());
    EXPECT_TRUE(v.empty());
}

TEST(vector, erase_with_back_until_empty)
{
    std::vector<int> v{1, 2, 3};
    erase_with_back(v, v.begin());
    erase_with_back(v, v.begin());
    erase_with_back(v, v.begin());
    EXPECT_TRUE(v.empty());
}

TEST(vector, erase_with_back_move_only)
{
    std::vector<std::unique_ptr<int>> v;
    for (int i = 0; i < 3; ++i) {
        v.push_back(std::make_unique<int>(i));
    }
    int* last = v.back().get();
    erase_with_back(v, v.begin());
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].get(), last);
    EXPECT_EQ(*v[0], 2);
    EXPECT_EQ(*v[1], 1);
}
