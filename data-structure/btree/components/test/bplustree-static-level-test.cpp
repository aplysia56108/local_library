#include <cassert>
#include <iostream>

#include "data-structure/btree/bplustree-lazysegtree.hpp"

using Traits = Bplustree::AggregateTraits<
    SumMonoid, Action<long long, long long, AddSumMapping, AddComposition>,
    true, 4>;
using Pools = Bplustree::NodePools<Traits>;
using Access = Bplustree::NodeAccess<Traits>;
using Bplustree::NodeType;

// 少数の Leaf だけで全 level の入口、上限超過時の fallback を検証する。
void test_level(Bplustree::pos_type level) {
  const auto a = Pools::make_leaf(3);
  const auto b = Pools::make_leaf(7);
  auto root = Pools::make_bottom();
  auto& bottom = Pools::get<NodeType::Bottom>(root);
  bottom.move_child<true, false>(0, a, root);
  bottom.move_child<true, false>(1, b, root);
  bottom.refresh();

  for (Bplustree::pos_type i = 1; i <= level; ++i) {
    const auto parent_id = Pools::make_upper(i);
    auto& parent = Pools::get<NodeType::Upper>(parent_id);
    parent.move_child<true, false>(0, root, parent_id);
    parent.refresh();
    root = parent_id;
  }

  Access::with(root, [](auto& node) {
    node.push_reverse();
    node.push_lazy(10);
  });
  bool clean = true;
  assert(Access::locate<false>(root, 0, &clean) == b);
  assert(!clean);
  assert(Pools::leaves()[b].get() == 7);
  assert(Access::locate<true>(root, 0) == b);
  assert(Access::locate<true>(root, 1) == a);
  assert(Pools::leaves()[b].get() == 17);
  assert(Pools::leaves()[a].get() == 13);
  clean = true;
  assert(Access::locate<false>(root, 1, &clean) == a);
  assert(clean);
  Pools::recycle(root);
}

signed main() {
  for (Bplustree::pos_type level = 0; level <= 32; ++level)
    test_level(level);
  std::cerr << "passed\n";
}
