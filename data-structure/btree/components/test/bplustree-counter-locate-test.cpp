#include <cassert>
#include <iostream>

#include "data-structure/btree/bplustree-lazysegtree.hpp"

using Traits = Bplustree::AggregateTraits<
    SumMonoid, Action<long long, long long, AddSumMapping, AddComposition>,
    true, 4>;
using Pools = Bplustree::NodePools<Traits>;
using Access = Bplustree::NodeAccess<Traits>;
using Bplustree::NodeType;
using id_type = Pools::id_type;

struct Chain {
  id_type root, first, last;
};

// Two separately allocated leaves per bottom, then a thin chain of Upper nodes.
// This reaches high levels without exponential memory consumption.
Chain make_chain(long long level, long long first, long long last) {
  Chain result{Pools::make_bottom(), Pools::make_leaf(first), Pools::make_leaf(last)};
  auto& bottom = Pools::get<NodeType::Bottom>(result.root);
  bottom.move_child<true, false>(0, result.first, result.root);
  bottom.move_child<true, false>(1, result.last, result.root);
  bottom.refresh();
  for (long long i = 1; i <= level; ++i) {
    const auto parent_id = Pools::make_upper(static_cast<Bplustree::pos_type>(i));
    auto& parent = Pools::get<NodeType::Upper>(parent_id);
    parent.move_child<true, false>(0, result.root, parent_id);
    parent.refresh();
    result.root = parent_id;
  }
  return result;
}

void test_level(long long level) {
  const auto left = make_chain(level == 0 ? 0 : level - 1, 3, 7);
  auto root = left.root;
  Chain right{};
  if (level > 0) {
    right = make_chain(level - 1, 11, 15);
    root = Pools::make_upper(static_cast<Bplustree::pos_type>(level));
    auto& parent = Pools::get<NodeType::Upper>(root);
    parent.move_child<true, false>(0, left.root, root);
    parent.move_child<true, false>(1, right.root, root);
    parent.refresh();
  }

  Access::with(root, [](auto& node) {
    node.push_reverse();
    node.push_lazy(10);
  });

  if (level > 0) {
    bool clean = true;
    assert(Access::locate<false>(root, 0, &clean) == right.last);
    assert(!clean);
    assert(Pools::leaves()[right.last].get() == 15);
    assert(Access::locate<true>(root, 0) == right.last);
    assert(Access::locate<true>(root, 1) == right.first);
    assert(Pools::leaves()[right.last].get() == 25);
    assert(Pools::leaves()[right.first].get() == 21);
    // Locating one branch must not eagerly materialize the other.
    clean = true;
    assert(Access::locate<false>(root, 2, &clean) == left.last);
    assert(!clean);
    assert(Pools::leaves()[left.last].get() == 7);
  }

  const auto offset = level == 0 ? 0UL : 2UL;
  bool clean = true;
  assert(Access::locate<false>(root, offset, &clean) == left.last);
  assert(!clean);
  assert(Access::locate<true>(root, offset) == left.last);
  assert(Access::locate<true>(root, offset + 1) == left.first);
  assert(Pools::leaves()[left.last].get() == 17);
  assert(Pools::leaves()[left.first].get() == 13);
  clean = true;
  assert(Access::locate<false>(root, offset + 1, &clean) == left.first);
  assert(clean);

  // A non-root starting node (as used by iterator advance) reads its own level.
  assert(Access::locate<true>(left.root, 0) == left.last);
  Pools::recycle(root);
}

signed main() {
  for (long long level = 0; level <= 32; ++level)
    test_level(level);
  test_level(255);  // full pos_type range, no static-level cutoff
  std::cerr << "passed\n";
}
