#include "meadow/rse/ReactiveStateEngine.h"

#include <gtest/gtest.h>

namespace
{
TEST(ReactiveStateEngine, computes_from_values)
{
    ReactiveStateEngine engine;
    rse::Value<int> a, b;
    rse::Computed<int> c;
    int num_computes = 0;
    c.register_updater([&] {
        ++num_computes;
        return a.get() + b.get();
    });
    EXPECT_EQ(num_computes, 0); // No dry-run at registration.
    a.set(1);
    b.set(2);
    EXPECT_EQ(c.get(), 3);
    EXPECT_EQ(num_computes, 1);
    EXPECT_EQ(c.get(), 3);
    EXPECT_EQ(num_computes, 1);
    b.set(3);
    EXPECT_EQ(c.get(), 4);
    EXPECT_EQ(num_computes, 2);
    b.set(3); // Not different.
    EXPECT_EQ(c.get(), 4);
    EXPECT_EQ(num_computes, 2);
}

TEST(ReactiveStateEngine, computes_from_computed)
{
    ReactiveStateEngine engine;
    rse::Value<int> a;
    rse::Computed<int> b, c;
    int num_c_computes = 0;
    b.register_updater([&] {
        return a.get() / 2;
    });
    c.register_updater([&] {
        ++num_c_computes;
        return b.get() * 10;
    });
    a.set(2);
    EXPECT_EQ(c.get(), 10);
    EXPECT_EQ(num_c_computes, 1);
    a.set(3); // b doesn't change, c doesn't need to be recomputed.
    EXPECT_EQ(c.get(), 10);
    EXPECT_EQ(num_c_computes, 1);
    a.set(4);
    EXPECT_EQ(c.get(), 20);
    EXPECT_EQ(num_c_computes, 2);
}

TEST(ReactiveStateEngine, dependencies_change)
{
    ReactiveStateEngine engine;
    rse::Value<bool> use_a = true;
    rse::Value<int> a = 1, b = 2;
    rse::Computed<int> c;
    int num_computes = 0;
    c.register_updater([&] {
        ++num_computes;
        return use_a.get() ? a.get() : b.get();
    });
    EXPECT_EQ(c.get(), 1);
    EXPECT_EQ(num_computes, 1);
    b.set(3); // Not a dependency now.
    EXPECT_EQ(c.get(), 1);
    EXPECT_EQ(num_computes, 1);
    use_a.set(false);
    EXPECT_EQ(c.get(), 3);
    EXPECT_EQ(num_computes, 2);
    a.set(4); // Not a dependency any more.
    EXPECT_EQ(c.get(), 3);
    EXPECT_EQ(num_computes, 2);
    b.set(5);
    EXPECT_EQ(c.get(), 5);
    EXPECT_EQ(num_computes, 3);
}

TEST(ReactiveStateEngine, dependencies_change_order)
{
    ReactiveStateEngine engine;
    rse::Value<bool> a_first = true;
    rse::Value<int> a = 1, b = 2;
    rse::Computed<int> c;
    int num_computes = 0;
    c.register_updater([&] {
        ++num_computes;
        if (a_first.get()) {
            return a.get() * 10 + b.get();
        }
        const int vb = b.get();
        return a.get() * 10 + vb;
    });
    EXPECT_EQ(c.get(), 12);
    a_first.set(false);
    EXPECT_EQ(c.get(), 12);
    EXPECT_EQ(num_computes, 2);
    a.set(3);
    EXPECT_EQ(c.get(), 32);
    b.set(4);
    EXPECT_EQ(c.get(), 34);
    EXPECT_EQ(num_computes, 4);
}

TEST(ReactiveStateEngine, modifier)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<vector<int>> b;
    rse::Computed<size_t> c;
    int num_c_computes = 0;
    b.register_modifier([&](vector<int>& v) {
        const int x = a.get();
        if (x < 0) {
            return false; // Negative values are ignored.
        }
        v.push_back(x);
        return true;
    });
    c.register_updater([&] {
        ++num_c_computes;
        return b.get().size();
    });
    EXPECT_EQ(b.get(), vector<int>{1});
    EXPECT_EQ(c.get(), 1u);
    EXPECT_EQ(num_c_computes, 1);
    a.set(-1); // b reports no change, c doesn't need to be recomputed.
    EXPECT_EQ(b.get(), vector<int>{1});
    EXPECT_EQ(c.get(), 1u);
    EXPECT_EQ(num_c_computes, 1);
    a.set(2);
    EXPECT_EQ(b.get(), (vector<int>{1, 2}));
    EXPECT_EQ(c.get(), 2u);
    EXPECT_EQ(num_c_computes, 2);
}

TEST(ReactiveStateEngine, version)
{
    ReactiveStateEngine engine;
    rse::Value<int> a, b;
    rse::Computed<rse::Timestamp> version;
    version.register_version(a);
    EXPECT_TRUE(version.update_if_needed());
    EXPECT_FALSE(version.update_if_needed());
    b.set(1);
    EXPECT_FALSE(version.update_if_needed());
    a.set(1);
    EXPECT_TRUE(version.update_if_needed());
    EXPECT_FALSE(version.update_if_needed());
}

TEST(ReactiveStateEngine, mark_all_computed_nodes_out_of_date)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<int> b;
    int num_computes = 0;
    b.register_updater([&] {
        ++num_computes;
        return a.get();
    });
    EXPECT_EQ(b.get(), 1);
    engine.mark_all_computed_nodes_out_of_date();
    EXPECT_EQ(b.get(), 1);
    EXPECT_EQ(num_computes, 2);
}
} // namespace
