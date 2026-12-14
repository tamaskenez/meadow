#include "meadow/rse/ReactiveStateEngine.h"

ReactiveStateEngine* last_created_rse = nullptr;

namespace rse
{
void ValueNodeBase::set_timestamp_and_mark_downstream_nodes_out_of_date(Timestamp new_timestamp)
{
    timestamp = new_timestamp;
    rse->call_observer(change_observer_fn);
    for (auto* d : downstream_nodes) {
        d->mark_this_and_downstream_nodes_out_of_date();
    }
}

void ComputedNodeBase::mark_this_and_downstream_nodes_out_of_date()
{
    // We assume that if this is not up-to-date then no downstream nodes will up-to-date since no node can be up-to-date
    // without first making sure its upstream nodes are up-to-date.
    if (up_to_date) {
        up_to_date = false;
        rse->call_observer(out_of_date_observer_fn);
        for (auto* d : downstream_nodes) {
            d->mark_this_and_downstream_nodes_out_of_date();
        }
    }
}

void NodeBase::add_downstream_node(ComputedNodeBase* cnb)
{
    CHECK(!ra::contains(downstream_nodes, cnb));
    downstream_nodes.push_back(cnb);
}

void NodeBase::remove_downstream_node(ComputedNodeBase* cnb)
{
    auto it = ra::find(downstream_nodes, cnb);
    CHECK(it != downstream_nodes.end());
    erase_with_back(downstream_nodes, it);
}

namespace
{
NodeBase* as_node_base(const UpstreamNode& un)
{
    return const_cast<NodeBase*>(switch_variant(
      un,
      [](const NodeBase* x) {
          return x;
      },
      [](const ComputedNodeBase* x) -> const NodeBase* {
          return x;
      }
    ));
}
} // namespace

#if 0
ScopedUndoables::~ScopedUndoables()
{
    if (that) {
        that->finish_undoables();
    }
}
#endif
} // namespace rse

ReactiveStateEngine::ReactiveStateEngine()
{
    last_created_rse = this;
}

ReactiveStateEngine::~ReactiveStateEngine()
{
    if (last_created_rse == this) {
        last_created_rse = nullptr;
    }
}

void ReactiveStateEngine::call_observer(const function<void()>& observer_fn)
{
    if (!observer_fn) {
        return;
    }
#ifndef NDEBUG
    CHECK(!in_observer);
    in_observer = true;
#endif
    observer_fn();
#ifndef NDEBUG
    in_observer = false;
#endif
}

void ReactiveStateEngine::add_to_input_collector_if_needed(rse::UpstreamNode node)
{
    // Every read goes through here.
    DCHECK(!in_observer);
    if (current_collector && !ra::contains(current_collector->upstream_nodes_collector, node)) {
        current_collector->upstream_nodes_collector.push_back(node);
    }
}

bool ReactiveStateEngine::update_if_needed_core(const rse::ComputedNodeBase& cnb)
{
    auto& cnb_mutable = const_cast<rse::ComputedNodeBase&>(cnb);
    add_to_input_collector_if_needed(rse::as_upstream_node_pointer(cnb_mutable));
    return update_if_needed_core2(cnb_mutable);
}

bool ReactiveStateEngine::update_if_needed_core2(rse::ComputedNodeBase& vk)
{
    if (vk.up_to_date) {
        // This might be an input variable (no update_fn, always up-to-date) or normal variable that happens to be
        // up-to-date.
#ifndef NDEBUG
        // If this is up-to-date, the upstream variables
        // - must be all up-to-date
        // - they must not have a timestamp greater than upstream_processed_until_timestamp.
        for (auto& uv : vk.upstream_nodes) {
            switch_variant(
              uv,
              [&](const rse::NodeBase* x) {
                  CHECK(x->timestamp <= vk.upstream_processed_until_timestamp);
              },
              [&](const rse::ComputedNodeBase* x) {
                  CHECK(x->up_to_date && x->timestamp <= vk.upstream_processed_until_timestamp);
              }
            );
        }
#endif
        return false;
    }

    CHECK(vk.compute_and_update_if_different_fn);
    CHECK(!vk.computing); // Cycle in the dependencies.

#ifndef NDEBUG
    // If this is not up-to-date, the downstream variables must be out-of-date, too.
    for (auto* dv : vk.downstream_nodes) {
        CHECK(!dv->up_to_date);
    }
#endif

    // Make sure all upstream dependencies are up-to-date. The upstream nodes are those of the last update, if they're
    // not newer than the last update, this node doesn't need to be recomputed. If the node needs to be recomputed
    // anyway, there's no need to check the upstream nodes, the compute function updates the ones it actually needs. The
    // fixed upstream nodes are not queried by the compute function, they must be updated here.
    auto max_upstream_timestamp = vk.upstream_processed_until_timestamp;
    const bool check_upstream_nodes = vk.upstream_processed_until_timestamp != 0 || vk.fixed_upstream_nodes;
    for (auto& uv : check_upstream_nodes ? span(vk.upstream_nodes) : span<rse::UpstreamNode>()) {
        switch_variant(
          uv,
          [&](const rse::NodeBase* x) {
              max_upstream_timestamp = std::max(max_upstream_timestamp, x->timestamp);
          },
          [&](const rse::ComputedNodeBase* x) {
              update_if_needed_core2(const_cast<rse::ComputedNodeBase&>(*x));
              max_upstream_timestamp = std::max(max_upstream_timestamp, x->timestamp);
          }
        );
    }
    bool changed = false;
    if (vk.upstream_processed_until_timestamp == 0 || vk.upstream_processed_until_timestamp < max_upstream_timestamp) {
        changed = compute_and_update_upstream_nodes(vk);
        // The upstream nodes may have changed, all of them are up-to-date now.
        // The initial timestamp of the nodes is 1, so this is not 0 even if there are no upstream nodes.
        max_upstream_timestamp = std::max(Timestamp(1), this->max_upstream_timestamp(vk));
    }
    if (changed) {
        vk.timestamp = next_timestamp++;
    }
    vk.up_to_date = true;
    vk.upstream_processed_until_timestamp = max_upstream_timestamp;
    return changed;
}

bool ReactiveStateEngine::compute_and_update_upstream_nodes(rse::ComputedNodeBase& cnb)
{
    // The fixed upstream nodes are not collected, the compute function must not query nodes.
    auto* const prev_collector = std::exchange(current_collector, cnb.fixed_upstream_nodes ? nullptr : &cnb);
    cnb.upstream_nodes_collector.clear();
    cnb.computing = true;
    const bool changed = cnb.compute_and_update_if_different_fn();
    cnb.computing = false;
    current_collector = prev_collector;

    if (cnb.fixed_upstream_nodes) {
        return changed;
    }

    // Optimized for few upstream nodes which rarely change. The collected nodes are unique.
    auto& new_nodes = cnb.upstream_nodes_collector;
    auto& old_nodes = cnb.upstream_nodes;
    if (new_nodes == old_nodes) {
        return changed;
    }

    // Register this node at the new upstream nodes. Clear the nodes still used in `old_nodes`, the remaining ones are
    // no longer used, unregister from them. The cleared items break the order of `old_nodes`, so the lookup is a linear
    // search, not a binary one, there's no point sorting them.
    const rse::UpstreamNode cleared = static_cast<const rse::NodeBase*>(nullptr);
    for (auto& n : new_nodes) {
        auto it = ra::find(old_nodes, n);
        if (it == old_nodes.end()) {
            rse::as_node_base(n)->add_downstream_node(&cnb);
        } else {
            *it = cleared;
        }
    }
    for (auto& o : old_nodes) {
        if (o != cleared) {
            rse::as_node_base(o)->remove_downstream_node(&cnb);
        }
    }
    // Swap instead of move, so the collector keeps a buffer.
    std::swap(old_nodes, new_nodes);
    return changed;
}

void ReactiveStateEngine::register_updater_core_finalize(
  rse::ComputedNodeBase& v, optional<initializer_list<rse::UpstreamNode>> fixed_upstream_nodes
)
{
    if (fixed_upstream_nodes) {
        v.fixed_upstream_nodes = true;
        for (auto& uv : *fixed_upstream_nodes) {
            if (!ra::contains(v.upstream_nodes, uv)) {
                v.upstream_nodes.push_back(uv);
                rse::as_node_base(uv)->add_downstream_node(&v);
            }
        }
    }
    auto itb = all_computed_nodes.insert(&v);
    CHECK(itb.second);
}

#if 0
rse::ScopedUndoables ReactiveStateEngine::begin_undoables()
{
    CHECK(!undoables_collector);
    undoables_collector.emplace();
    return rse::ScopedUndoables(this);
}

void ReactiveStateEngine::finish_undoables()
{
    CHECK(undoables_collector);
    undoables_collector->execute_redo();
    if (!undoables_collector->undo_redo_ops.empty()) {
        push_to_undo_redo_history(UndoRedoNode(MOVE(*undoables_collector)));
    }
    undoables_collector.reset();
}

ReactiveStateEngine::UndoRedoNodeBase::UndoRedoNodeBase(function<void()> undo_fn, function<void()> redo_fn)
    : undo_redo_ops({pair(MOVE(undo_fn), MOVE(redo_fn))})
{
}

void ReactiveStateEngine::UndoRedoNodeBase::push_back(function<void()> undo_fn, function<void()> redo_fn)
{
    undo_redo_ops.push_back(pair(MOVE(undo_fn), MOVE(redo_fn)));
}

void ReactiveStateEngine::UndoRedoNodeBase::execute_undo()
{
    for (auto it = undo_redo_ops.rbegin(); it != undo_redo_ops.rend(); ++it) {
        it->first();
    }
}
void ReactiveStateEngine::UndoRedoNodeBase::execute_redo()
{
    for (auto& op : undo_redo_ops) {
        op.second();
    }
}

ReactiveStateEngine::UndoRedoNode::UndoRedoNode(UndoRedoNodeBase base)
    : UndoRedoNodeBase(MOVE(base))
    , system_time_point(chr::system_clock::now())
    , steady_time_point(chr::steady_clock::now())
{
}

ReactiveStateEngine::UndoRedoNode::UndoRedoNode(function<void()> undo_fn, function<void()> redo_fn)
    : UndoRedoNodeBase(MOVE(undo_fn), MOVE(redo_fn))
    , system_time_point(chr::system_clock::now())
    , steady_time_point(chr::steady_clock::now())
{
}

void ReactiveStateEngine::push_to_undo_redo_history(UndoRedoNode node)
{
    undo_redo_history.erase(undo_redo_history.begin() + iicast<ptrdiff_t>(next_node_to_redo), undo_redo_history.end());
    undo_redo_history.push_back(MOVE(node));
    next_node_to_redo = undo_redo_history.size();
}

void ReactiveStateEngine::undoable_op_received(function<void()> undo_fn, function<void()> redo_fn)
{
    if (undoables_collector) {
        undoables_collector->push_back(MOVE(undo_fn), MOVE(redo_fn));
    } else {
        redo_fn();
        push_to_undo_redo_history(UndoRedoNode(MOVE(undo_fn), MOVE(redo_fn)));
    }
}
#endif

void ReactiveStateEngine::mark_all_computed_nodes_out_of_date()
{
    DCHECK(!in_observer);
    // Note that marking is single node out of date, without marking all downstream nodes out of date, is illegal.
    // Here we're marking all nodes out of date, that's why it's fine.
    for (auto* v : all_computed_nodes) {
        if (v->up_to_date) {
            v->up_to_date = false;
            call_observer(v->out_of_date_observer_fn);
        }
        // Marking it out of date is not enough, it won't get updated if it thinks the oldest upstream is younger then
        // itself.
        v->upstream_processed_until_timestamp = 0;
    }
}

rse::Timestamp ReactiveStateEngine::update_if_needed_get_timestamp(const rse::ComputedNodeBase& k)
{
    update_if_needed_core(k);
    return k.timestamp;
}

rse::Timestamp ReactiveStateEngine::get_timestamp_of_node_being_updated()
{
    CHECK(this->current_collector);
    return current_collector->timestamp;
}

rse::Timestamp ReactiveStateEngine::max_upstream_timestamp(const rse::ComputedNodeBase& cnb)
{
    Timestamp result = 0;
    for (auto& uv : cnb.upstream_nodes) {
        result = std::max(result, rse::as_node_base(uv)->timestamp);
    }
    return result;
}
