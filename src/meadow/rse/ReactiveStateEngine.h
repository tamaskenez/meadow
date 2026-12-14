#pragma once

#include <meadow/cppext.h>
#include <meadow/evariant.h>
#include <meadow/vector.h>

// Manages a (possibly nested) struct such that
//
// - the user can register update functions for the fields
// - the update functions query other fields in the struct and return the new value of the field they compute the value
//   for
// - this engine detects which field was needed to compute the value of which field, on each update, so the
//   dependencies may change from update to update
// - when one field changes, automatically marks dependent fields dirty
// - setting and getting the values of the fields must be done through the get/set methods of the nodes
// - each node belongs to the engine which was created last before the node was constructed
//
// Example:
//
//     struct State {
//         ReactiveStateEngine engine; // Must precede the nodes.
//         rse::Value<int> a, b;
//         rse::Computed<int> c;
//     } state;
//
//     state.c.register_updater([&state] {
//         return state.a.get() + state.b.get();
//     });
//     state.a.set(1);
//     state.b.set(2);
//     fmt::println("c: {}", state.c.get()); // prints 3
//
// Discussion about alternatives, ideas, improvements: https://claude.ai/artifact/9KmKUdg2pV7di2t8NU58iZ

class ReactiveStateEngine;

// Set by the constructor of ReactiveStateEngine, read by the constructor of the nodes.
extern ReactiveStateEngine* last_created_rse;

namespace rse
{
using Timestamp = uint64_t;
class ComputedNodeBase;

class NodeBase
{
    friend class ::ReactiveStateEngine;

protected:
    explicit NodeBase(const char* debug_name_arg)
        : rse(last_created_rse)
        , debug_name(debug_name_arg)
    {
        CHECK(rse); // A ReactiveStateEngine must be created before the nodes.
    }
    // The engine and other nodes refer to nodes by address.
    NodeBase(const NodeBase&) = delete;
    NodeBase(NodeBase&&) = delete;
    void operator=(const NodeBase&) = delete;
    void operator=(NodeBase&&) = delete;

    // One node can only be added only once.
    void add_downstream_node(ComputedNodeBase* downstream_node);
    // The node must have been added.
    void remove_downstream_node(ComputedNodeBase* downstream_node);

    ReactiveStateEngine* rse;
    const char* debug_name;
    Timestamp timestamp = 1;
    vector<ComputedNodeBase*> downstream_nodes; // Variables depending on this variable.
};

// The common, type-independent part of the `Value` nodes.
class ValueNodeBase : public NodeBase
{
    friend class ::ReactiveStateEngine;

public:
    // `observer_fn` is called each time the value changes: when a modifier function which compares the values finds
    // them different, and always by the ones which don't compare (e.g. `set_as_different`, `mark_changed_get_ref`).
    // Unlike the out-of-date observer of the computed nodes, it doesn't depend on whether the node has been read.
    //
    // The same restrictions apply as to the out-of-date observers: it's called in the middle of the change (with
    // `mark_changed_get_ref`, before the caller modifies the value), so it must not read or modify any node, only
    // record that this node has changed.
    void register_change_observer(function<void()> observer_fn)
    {
        CHECK(!change_observer_fn);
        change_observer_fn = MOVE(observer_fn);
    }

protected:
    explicit ValueNodeBase(const char* debug_name_arg)
        : NodeBase(debug_name_arg)
    {
    }

    // To be called on each change. Also calls `change_observer_fn` if set.
    void set_timestamp_and_mark_downstream_nodes_out_of_date(Timestamp new_timestamp);

    function<void()> change_observer_fn;
};

using UpstreamNode = variant<const rse::NodeBase*, const rse::ComputedNodeBase*>;

class ComputedNodeBase : public NodeBase
{
    friend class ::ReactiveStateEngine;
    friend class ValueNodeBase;

public:
    // `observer_fn` is called when the node goes from up-to-date to out-of-date. Nodes start out-of-date, so it's not
    // called until the node has been read, and after a call it's not called again until the node is read again.
    //
    // Note that the sole purpose of this observer is to extend the propagation of invalidation beyond the boundaries of
    // the tree inside the ReactiveStateEngine, such as into an external, independent subsystem, like UI. That's why,
    // and because the observer_fn is called in the middle of the invalidation: it must not read or modify any node,
    // only record that this node has to be re-read later.
    void register_out_of_date_observer(function<void()> observer_fn)
    {
        CHECK(!out_of_date_observer_fn);
        out_of_date_observer_fn = MOVE(observer_fn);
    }

protected:
    explicit ComputedNodeBase(const char* debug_name_arg)
        : NodeBase(debug_name_arg)
    {
    }

    void mark_this_and_downstream_nodes_out_of_date();

    bool up_to_date = false;
    // Set while compute_and_update_if_different_fn is running, to detect cycles.
    bool computing = false;
    // The upstream nodes were specified at registration, they're not collected during the updates.
    bool fixed_upstream_nodes = false;
    // If the input nodes' timestamps are not greater than this value, this node doesn't need to be recomputed and
    // can be marked up to date. 0 means the node must be recomputed.
    Timestamp upstream_processed_until_timestamp = 0;
    // Nodes which this nodes's compute_and_update_if_different_fn used as input in the last update. Unique, in the
    // order of the first query.
    vector<UpstreamNode> upstream_nodes;
    // The nodes compute_and_update_if_different_fn queries are collected here during an update, then compared to
    // `upstream_nodes`. Kept between updates to reuse its capacity.
    vector<UpstreamNode> upstream_nodes_collector;
    function<bool()> compute_and_update_if_different_fn; // Return true if changed.
    function<void()> out_of_date_observer_fn;
};

// An inner node in the graph, it holds a value which can only be changed through a registered updater function which is
// invoked automatically when the node's inputs, the upstream nodes have been changed.
template<class V>
class Computed : public ComputedNodeBase
{
public:
    Computed()
        : ComputedNodeBase(typeid(V).name())
    {
    }

    explicit Computed(const char* debug_name_arg)
        : ComputedNodeBase(debug_name_arg)
    {
    }

    // See the corresponding functions of ReactiveStateEngine.
    template<class Fn, class... UpstreamNodes>
    void register_updater(Fn compute_fn);

    template<class Fn, class... UpstreamNodes>
    void register_updater(Fn compute_fn, const UpstreamNodes&... inputs);

    template<class Fn, class... UpstreamNodes>
    void register_modifier(Fn modify_fn);

    template<class Fn, class... UpstreamNodes>
    void register_modifier(Fn modify_fn, const UpstreamNodes&... inputs);

    template<class... UpstreamNodes>
    void register_version(const UpstreamNodes&... inputs);

    bool update_if_needed() const;

    const V& get() const;

    NODIS Timestamp update_if_needed_get_timestamp() const;

private:
    friend class ::ReactiveStateEngine;
    V v{};
};

// A node whose value is set from the outside. It has simple value semantics, can be set (through ReactiveStateEngine)
// as a whole.
template<class V>
class Value : public ValueNodeBase
{
public:
    Value()
        : ValueNodeBase(typeid(V).name())
    {
    }

    Value(V v_arg)
        : ValueNodeBase(typeid(V).name())
        , v(MOVE(v_arg))
    {
    }

    // See the corresponding functions of ReactiveStateEngine.
    const V& get() const;

    NODIS Timestamp get_timestamp() const;

    template<class W>
    bool set(W&& new_value);

    template<class W>
    void set_as_different(W&& new_value);

    template<class W>
    V exchange(W&& new_value);

    V& mark_changed_get_ref();

    template<class Key, class Mapped>
    auto insert(pair<Key, Mapped> new_value);

    template<class W>
    void push_back(W&& new_value);

private:
    friend class ::ReactiveStateEngine;
    V v{};
};

#if 0
    // Like Value but undoable.
    template<class V>
    class UndoableValue : public NodeBase {
    public:
        UndoableValue() = default;

        explicit UndoableValue(V v_arg)
            : v(MOVE(v_arg)) {
        }

    private:
        friend class ::ReactiveStateEngine;
        V v;
    };
#endif

template<class T>
UpstreamNode as_upstream_node_pointer(T& x)
{
    static_assert(std::is_base_of_v<NodeBase, T>, "Only types derived from NodeBase are allowed.");
    if constexpr (std::is_base_of_v<ComputedNodeBase, T>) {
        auto* non_const_x_pointer = const_cast<std::remove_const_t<T>*>(&x);
        return static_cast<ComputedNodeBase*>(non_const_x_pointer);
    } else {
        return static_cast<const NodeBase*>(&x);
    }
}

#if 0

    class ScopedUndoables {
        friend class ::ReactiveStateEngine;
        ::ReactiveStateEngine *that;

        explicit ScopedUndoables(::ReactiveStateEngine *that_arg)
            : that(that_arg) {
        }

    public:
        ScopedUndoables(const ScopedUndoables &) = delete;

        void operator=(const ScopedUndoables &) = delete;

        ScopedUndoables(ScopedUndoables &&y) noexcept
            : that(y.that) {
            y.that = nullptr;
        }

        ~ScopedUndoables();
    };
#endif
} // namespace rse

class ReactiveStateEngine
{
    friend class rse::ValueNodeBase;
    friend class rse::ComputedNodeBase;

public:
    using Timestamp = rse::Timestamp;

    ReactiveStateEngine();
    ~ReactiveStateEngine();
    // The nodes refer to the engine by address.
    ReactiveStateEngine(const ReactiveStateEngine&) = delete;
    void operator=(const ReactiveStateEngine&) = delete;

    // The upstream nodes are the nodes `compute_fn` queries, collected on each update.
    template<class V, class Fn>
    void register_updater(rse::Computed<V>& k, Fn compute_fn)
    {
        register_updater_core(k, function<V()>(MOVE(compute_fn)), nullopt);
    }

    // The upstream nodes are fixed, `compute_fn` must not query any nodes.
    template<class V, class Fn, class... UpstreamNodes>
    void register_updater(rse::Computed<V>& k, Fn compute_fn, const UpstreamNodes&... upstream_nodes)
    {
        register_updater_core(
          k,
          function<V()>(MOVE(compute_fn)),
          initializer_list<rse::UpstreamNode>{rse::as_upstream_node_pointer(upstream_nodes)...}
        );
    }

    // Like `register_updater` but `modify_fn` takes a `V&` referring to the current value of `k`, modifies it in place
    // and returns true if it has changed it. The value is not compared to the previous one.
    template<class V, class Fn>
    void register_modifier(rse::Computed<V>& k, Fn modify_fn)
    {
        register_modifier_core(k, function<bool(V&)>(MOVE(modify_fn)), nullopt);
    }

    // The upstream nodes are fixed, `modify_fn` must not query any nodes.
    template<class V, class Fn, class... UpstreamNodes>
    void register_modifier(rse::Computed<V>& k, Fn modify_fn, const UpstreamNodes&... upstream_nodes)
    {
        register_modifier_core(
          k,
          function<bool(V&)>(MOVE(modify_fn)),
          initializer_list<rse::UpstreamNode>{rse::as_upstream_node_pointer(upstream_nodes)...}
        );
    }

    // Return true if it had to be updated (the value has changed during the update).
    template<class V>
    bool update_if_needed(const rse::Computed<V>& k)
    {
        return update_if_needed_core(k);
    }

    // Query the value of k. Might call the updater function.
    template<class V>
    const V& get(const rse::Computed<V>& k)
    {
        update_if_needed_core(const_cast<rse::Computed<V>&>(k));
        return k.v;
    }

    template<class V>
    const V& get(const rse::Value<V>& k)
    {
        add_to_input_collector_if_needed(&k);
        return k.v;
    }
#if 0
    template<class V>
    const V &get(const rse::UndoableValue<V> &k) {
        add_to_input_collector_if_needed(k);
        return k.v;
    }
#endif

    template<class V>
    NODIS Timestamp get_timestamp(const rse::Value<V>& k)
    {
        add_to_input_collector_if_needed(&k);
        return k.timestamp;
    }

    NODIS Timestamp update_if_needed_get_timestamp(const rse::ComputedNodeBase& k);

    // Should be called only from updater or modifier.
    NODIS Timestamp get_timestamp_of_node_being_updated();

    // Register `k` as a version indicator: its value is the greatest timestamp of `upstream_nodes`, so
    // `update_if_needed(k)` returns true if any of them changed since `k` was last updated.
    template<class... UpstreamNodes>
    void register_version(rse::Computed<Timestamp>& k, const UpstreamNodes&... upstream_nodes)
    {
        register_updater(
          k,
          [&k] {
              return max_upstream_timestamp(k);
          },
          upstream_nodes...
        );
    }

    void mark_all_computed_nodes_out_of_date();

    // Assign new value to the variable, and mark all transitive dependencies outdated if the new value is different
    // from the current one.
    template<class K, class V>
    bool set(rse::Value<K>& k, V&& new_value)
    {
        DCHECK(!in_observer);
        if (new_value == k.v) {
            return false;
        }
        k.v = std::forward<V>(new_value);
        k.set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        return true;
    }

    // Like `set` but do not compare new value to the existing value, always assume that it has changed.
    // `set_as_different` is a useful alternative to `set` if we don't want to call the equality operator for the type
    // (because it doesn't exist or expensive).
    template<class K, class V>
    void set_as_different(rse::Value<K>& k, V&& new_value)
    {
        DCHECK(!in_observer);
        k.v = std::forward<V>(new_value);
        k.set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
    }

    // Set new value and return old value.
    template<class K, class V>
    K exchange(rse::Value<K>& k, V&& new_value)
    {
        DCHECK(!in_observer);
        if (new_value == k.v) {
            return new_value;
        }
        auto old_value = MOVE(k.v);
        k.v = std::forward<V>(new_value);
        k.set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        return old_value;
    }

    // Mark downstream nodes as outdated and reveal reference.
    template<class K>
    K& mark_changed_get_ref(rse::Value<K>& k)
    {
        DCHECK(!in_observer);
        k.set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        return k.v;
    }

    // Assume K is a map with std interface. Return the return value of K::insert()
    template<class K, class Key, class Value>
    auto insert(rse::Value<K>& k, pair<Key, Value> new_value)
    {
        DCHECK(!in_observer);
        auto itb = k.v.insert(MOVE(new_value));
        if (itb.second) {
            k.set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        }
        return itb;
    }

    // Assume K is a container with push_back.
    template<class K, class Value>
    void push_back(rse::Value<K>& k, Value&& new_value)
    {
        DCHECK(!in_observer);
        k.v.push_back(std::forward<Value>(new_value));
        k.set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
    }
#if 0
    // Assume K is a map with std interface.
    template<class K, class Key, class Value>
    void insert_with_undo(rse::UndoableValue<K> &k, pair<Key, Value> new_value) {
        if (k.v.contains(new_value.first)) {
            return;
        }
        auto undo_fn = [this, k_in_undo = &k, new_value_first = new_value.first]() mutable {
            k_in_undo->v.erase(new_value_first);
            k_in_undo->set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        };
        auto redo_fn = [this, k_in_redo = &k, new_value_in_redo = MOVE(new_value)]() mutable {
            k_in_redo->v.insert(new_value_in_redo);
            k_in_redo->set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        };
        undoable_op_received(MOVE(undo_fn), MOVE(redo_fn));
    }
    // Assume K is a container with push_back.
    template<class K, class Value>
    void push_back_with_undo(rse::UndoableValue<K> &k, Value new_value) {
        auto undo_fn = [this, k_in_undo = &k]() mutable {
            k_in_undo->v.pop_back();
            k_in_undo->set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        };
        auto redo_fn = [this, k_in_redo = &k, new_value_in_redo = MOVE(new_value)]() mutable {
            k_in_redo->v.push_back(new_value_in_redo);
            k_in_redo->set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        };
        undoable_op_received(MOVE(undo_fn), MOVE(redo_fn));
    }
    template<class K, class Value>
    void set_with_undo(rse::UndoableValue<K> &k, Value new_value) {
        if (new_value == k.v) {
            return;
        }
        auto undo_fn = [this, k_in_undo = &k, old_value = k.v]() mutable {
            k_in_undo->v = old_value;
            k_in_undo->set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        };
        auto redo_fn = [this, k_in_redo = &k, new_value_in_redo = MOVE(new_value)]() mutable {
            k_in_redo->v = new_value_in_redo;
            k_in_redo->set_timestamp_and_mark_downstream_nodes_out_of_date(next_timestamp++);
        };
        undoable_op_received(MOVE(undo_fn), MOVE(redo_fn));
    }

    rse::ScopedUndoables begin_undoables();
#endif

private:
#if 0
    friend class rse::ScopedUndoables;

    struct UndoRedoNodeBase {
        // Not sure if it'll ever matter but execute undo_ops in reverse order.
        vector<pair<function<void()>, function<void()>>> undo_redo_ops;

        UndoRedoNodeBase() = default;

        UndoRedoNodeBase(function<void()> undo_fn, function<void()> redo_fn);

        void push_back(function<void()> undo_fn, function<void()> redo_fn);

        void execute_undo();

        void execute_redo();
    };
    struct UndoRedoNode : public UndoRedoNodeBase {
        chr::system_clock::time_point system_time_point;
        chr::steady_clock::time_point steady_time_point;

        explicit UndoRedoNode(UndoRedoNodeBase base);

        UndoRedoNode(function<void()> undo_fn, function<void()> redo_fn);
    };
#endif

    // The node whose compute function is running, the nodes it queries are collected into its
    // upstream_nodes_collector.
    rse::ComputedNodeBase* current_collector = nullptr;
    // The initial timestamp of the nodes is 1, the first change must be newer.
    Timestamp next_timestamp = 2;
    // Set while an observer is running, debug builds only. Every function that reads or modifies a node DCHECKs that
    // it's not set: an observer must not do either, see `register_out_of_date_observer`, `register_change_observer`.
    // Not under `#ifndef NDEBUG` to keep the layout independent of NDEBUG.
    bool in_observer = false;
#if 0
    optional<UndoRedoNodeBase> undoables_collector;
    deque<UndoRedoNode> undo_redo_history;
    size_t next_node_to_redo = 0; // Index into undo_redo_history.
#endif
    std::unordered_set<rse::ComputedNodeBase*> all_computed_nodes;

    // Calls `observer_fn` if set. In debug builds, rejects node accesses meanwhile.
    void call_observer(const function<void()>& observer_fn);
    void add_to_input_collector_if_needed(rse::UpstreamNode node);
    static Timestamp max_upstream_timestamp(const rse::ComputedNodeBase& cnb);
    bool update_if_needed_core(const rse::ComputedNodeBase& cnb);
    bool update_if_needed_core2(rse::ComputedNodeBase& cnb);
    // Call the compute function while collecting the nodes it queries, then update the connections if they changed.
    bool compute_and_update_upstream_nodes(rse::ComputedNodeBase& cnb);

    void register_updater_core_finalize(
      rse::ComputedNodeBase& cnb, optional<initializer_list<rse::UpstreamNode>> fixed_upstream_nodes
    );

#if 0
    void finish_undoables();
    // Discard the redoable nodes and append `node`.
    void push_to_undo_redo_history(UndoRedoNode node);

    void undoable_op_received(function<void()> undo_fn, function<void()> redo_fn);
#endif

    template<class V>
    void register_updater_core(
      rse::Computed<V>& k, function<V()> compute_fn_arg, optional<initializer_list<rse::UpstreamNode>> upstream_nodes
    )
    {
        CHECK(!k.compute_and_update_if_different_fn);
        k.compute_and_update_if_different_fn = [&k, compute_fn = MOVE(compute_fn_arg)]() -> bool {
            auto new_value = compute_fn();
            if (new_value == k.v) {
                return false;
            }
            k.v = MOVE(new_value);
            return true;
        };

        register_updater_core_finalize(k, upstream_nodes);
    }

    template<class V>
    void register_modifier_core(
      rse::Computed<V>& k,
      function<bool(V&)> modify_fn_arg,
      optional<initializer_list<rse::UpstreamNode>> upstream_nodes
    )
    {
        CHECK(!k.compute_and_update_if_different_fn);
        k.compute_and_update_if_different_fn = [&k, modify_fn = MOVE(modify_fn_arg)]() -> bool {
            return modify_fn(k.v);
        };

        register_updater_core_finalize(k, upstream_nodes);
    }
};

namespace rse
{
template<class V>
template<class Fn, class... UpstreamNodes>
void Computed<V>::register_updater(Fn compute_fn)
{
    rse->register_updater(*this, MOVE(compute_fn));
}

template<class V>
template<class Fn, class... UpstreamNodes>
void Computed<V>::register_updater(Fn compute_fn, const UpstreamNodes&... inputs)
{
    rse->register_updater(*this, MOVE(compute_fn), inputs...);
}

template<class V>
template<class Fn, class... UpstreamNodes>
void Computed<V>::register_modifier(Fn modify_fn)
{
    rse->register_modifier(*this, MOVE(modify_fn));
}

template<class V>
template<class Fn, class... UpstreamNodes>
void Computed<V>::register_modifier(Fn modify_fn, const UpstreamNodes&... inputs)
{
    rse->register_modifier(*this, MOVE(modify_fn), inputs...);
}

template<class V>
template<class... UpstreamNodes>
void Computed<V>::register_version(const UpstreamNodes&... inputs)
{
    static_assert(std::is_same_v<V, Timestamp>, "Only Computed<Timestamp> can be a version indicator.");
    rse->register_version(*this, inputs...);
}

template<class V>
bool Computed<V>::update_if_needed() const
{
    return rse->update_if_needed(*this);
}

template<class V>
const V& Computed<V>::get() const
{
    return rse->get(*this);
}

template<class V>
Timestamp Computed<V>::update_if_needed_get_timestamp() const
{
    return rse->update_if_needed_get_timestamp(*this);
}

template<class V>
const V& Value<V>::get() const
{
    return rse->get(*this);
}

template<class V>
Timestamp Value<V>::get_timestamp() const
{
    return rse->get_timestamp(*this);
}

template<class V>
template<class W>
bool Value<V>::set(W&& new_value)
{
    return rse->set(*this, std::forward<W>(new_value));
}

template<class V>
template<class W>
void Value<V>::set_as_different(W&& new_value)
{
    rse->set_as_different(*this, std::forward<W>(new_value));
}

template<class V>
template<class W>
V Value<V>::exchange(W&& new_value)
{
    return rse->exchange(*this, std::forward<W>(new_value));
}

template<class V>
V& Value<V>::mark_changed_get_ref()
{
    return rse->mark_changed_get_ref(*this);
}

template<class V>
template<class Key, class Mapped>
auto Value<V>::insert(pair<Key, Mapped> new_value)
{
    return rse->insert(*this, MOVE(new_value));
}

template<class V>
template<class W>
void Value<V>::push_back(W&& new_value)
{
    rse->push_back(*this, std::forward<W>(new_value));
}
} // namespace rse
