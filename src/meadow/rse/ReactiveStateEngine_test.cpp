#include "meadow/rse/ReactiveStateEngine.h"

#include <gtest/gtest.h>

#include <map>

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

TEST(ReactiveStateEngine, out_of_date_observer)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<int> b, c;
    b.register_updater([&] {
        return a.get() * 2;
    });
    c.register_updater([&] {
        return b.get() + 1;
    });
    int num_b_calls = 0, num_c_calls = 0;
    b.register_out_of_date_observer([&] {
        ++num_b_calls;
    });
    c.register_out_of_date_observer([&] {
        ++num_c_calls;
    });

    // Nodes start out-of-date, never read: no call.
    a.set(2);
    EXPECT_EQ(num_b_calls, 0);
    EXPECT_EQ(num_c_calls, 0);

    // Reading c makes both b and c up-to-date, a change reaches both.
    EXPECT_EQ(c.get(), 5);
    a.set(3);
    EXPECT_EQ(num_b_calls, 1);
    EXPECT_EQ(num_c_calls, 1);

    // Not called again until read.
    a.set(4);
    EXPECT_EQ(num_b_calls, 1);
    EXPECT_EQ(num_c_calls, 1);

    // Reading only b re-arms only b.
    EXPECT_EQ(b.get(), 8);
    a.set(5);
    EXPECT_EQ(num_b_calls, 2);
    EXPECT_EQ(num_c_calls, 1);

    // Called by mark_all_computed_nodes_out_of_date, too.
    EXPECT_EQ(c.get(), 11);
    engine.mark_all_computed_nodes_out_of_date();
    EXPECT_EQ(num_b_calls, 3);
    EXPECT_EQ(num_c_calls, 2);
}

TEST(ReactiveStateEngine, change_observer)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    int num_calls = 0;
    a.register_change_observer([&] {
        ++num_calls;
    });

    // Called on each change, without reading the node.
    a.set(2);
    EXPECT_EQ(num_calls, 1);
    a.set(3);
    EXPECT_EQ(num_calls, 2);

    // Not different.
    a.set(3);
    EXPECT_EQ(num_calls, 2);
    EXPECT_EQ(a.exchange(3), 3);
    EXPECT_EQ(num_calls, 2);

    EXPECT_EQ(a.exchange(4), 3);
    EXPECT_EQ(num_calls, 3);

    // These don't compare.
    a.set_as_different(4);
    EXPECT_EQ(num_calls, 4);
    a.mark_changed_get_ref() = 5;
    EXPECT_EQ(num_calls, 5);
}

TEST(ReactiveStateEngine, change_observer_containers)
{
    ReactiveStateEngine engine;
    rse::Value<std::map<int, int>> m;
    rse::Value<vector<int>> v;
    int num_m_calls = 0, num_v_calls = 0;
    m.register_change_observer([&] {
        ++num_m_calls;
    });
    v.register_change_observer([&] {
        ++num_v_calls;
    });
    m.insert(pair(1, 2));
    EXPECT_EQ(num_m_calls, 1);
    m.insert(pair(1, 3)); // Already there.
    EXPECT_EQ(num_m_calls, 1);
    v.push_back(1);
    EXPECT_EQ(num_v_calls, 1);
}

// Both kinds of observers are called by the same change, and the computed node is updated as usual.
TEST(ReactiveStateEngine, change_observer_with_downstream_nodes)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<int> b;
    b.register_updater([&] {
        return a.get() * 2;
    });
    int num_a_calls = 0, num_b_calls = 0;
    a.register_change_observer([&] {
        ++num_a_calls;
    });
    b.register_out_of_date_observer([&] {
        ++num_b_calls;
    });
    EXPECT_EQ(b.get(), 2);
    a.set(2);
    EXPECT_EQ(num_a_calls, 1);
    EXPECT_EQ(num_b_calls, 1);
    EXPECT_EQ(b.get(), 4);
}

#ifndef NDEBUG
TEST(ReactiveStateEngineDeathTest, change_observer_must_not_read)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    a.register_change_observer([&] {
        (void)a.get();
    });
    EXPECT_DEATH(a.set(2), "");
}

TEST(ReactiveStateEngineDeathTest, change_observer_must_not_modify)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1, other = 1;
    a.register_change_observer([&] {
        other.set(2);
    });
    EXPECT_DEATH(a.set(2), "");
}

// An out-of-date observer must not read or modify any node, enforced in debug builds.
TEST(ReactiveStateEngineDeathTest, out_of_date_observer_must_not_read)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<int> b;
    b.register_updater([&] {
        return a.get();
    });
    b.register_out_of_date_observer([&] {
        (void)a.get();
    });
    EXPECT_EQ(b.get(), 1);
    EXPECT_DEATH(a.set(2), "");
}

TEST(ReactiveStateEngineDeathTest, out_of_date_observer_must_not_read_computed)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<int> b;
    b.register_updater([&] {
        return a.get();
    });
    b.register_out_of_date_observer([&] {
        (void)b.get();
    });
    EXPECT_EQ(b.get(), 1);
    EXPECT_DEATH(a.set(2), "");
}

TEST(ReactiveStateEngineDeathTest, out_of_date_observer_must_not_modify)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1, other = 1;
    rse::Computed<int> b;
    b.register_updater([&] {
        return a.get();
    });
    b.register_out_of_date_observer([&] {
        // Even a set that wouldn't change the value.
        other.set(1);
    });
    EXPECT_EQ(b.get(), 1);
    EXPECT_DEATH(a.set(2), "");
}

TEST(ReactiveStateEngineDeathTest, out_of_date_observer_must_not_mark_all_out_of_date)
{
    ReactiveStateEngine engine;
    rse::Value<int> a = 1;
    rse::Computed<int> b;
    b.register_updater([&] {
        return a.get();
    });
    b.register_out_of_date_observer([&] {
        engine.mark_all_computed_nodes_out_of_date();
    });
    EXPECT_EQ(b.get(), 1);
    EXPECT_DEATH(a.set(2), "");
}
#endif

TEST(ReactiveStateEngineDeathTest, out_of_date_observer_can_be_registered_once)
{
    ReactiveStateEngine engine;
    rse::Computed<int> b;
    b.register_out_of_date_observer([] {});
    EXPECT_DEATH(b.register_out_of_date_observer([] {}), "");
}

TEST(ReactiveStateEngineDeathTest, change_observer_can_be_registered_once)
{
    ReactiveStateEngine engine;
    rse::Value<int> a;
    a.register_change_observer([] {});
    EXPECT_DEATH(a.register_change_observer([] {}), "");
}
} // namespace
