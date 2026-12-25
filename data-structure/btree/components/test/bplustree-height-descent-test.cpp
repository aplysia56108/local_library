#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <functional>
#include <iostream>

#include "data-structure/btree/bplustree-lazysegtree.hpp"
#include "data-structure/btree/bplustree-set.hpp"

namespace {
using Bplustree::NodeType;

// 4 要素と番兵を持つ高さ 1 の木の各 Bottom を細い Upper の鎖で包む。
// 指数的に要素数を増やさず、高さ 255 までの型付き下降を検証する。
template <class Tree, class Traits>
struct TallTree : Tree {
  using Tree::Tree;

  void raise(Bplustree::pos_type level) {
    using Pools = Bplustree::NodePools<Traits>;
    using id_type = typename Pools::id_type;
    Pools::reserve_for_operation(0, 0, 2 * std::size_t(level) + 1);
    const auto old = this->root_;
    const auto& root = Pools::template get<NodeType::Upper>(old);
    assert(root.level == 1 && root.count == 2);
    auto ids = root.children;
    Pools::template recycle<false>(old);
    for (std::size_t j = 0; j < 2; ++j) {
      for (Bplustree::pos_type i = 1; i < level; ++i) {
        const auto parent = Pools::make_upper(i);
        auto& node = Pools::template get<NodeType::Upper>(parent);
        node.template move_child<true, false>(0, ids[j], parent);
        node.refresh();
        ids[j] = parent;
      }
    }
    const id_type id = Pools::make_upper(level);
    auto& node = Pools::template get<NodeType::Upper>(id);
    node.template move_child<true, false>(0, ids[0], id);
    node.template move_child<true, false>(1, ids[1], id);
    node.refresh();
    this->root_ = id;
    Bplustree::IteratorEpoch<Traits>::invalidate_all();
  }
};

void test_level(Bplustree::pos_type level) {
  using A = Action<long long, long long, AddSumMapping, AddComposition>;
  using Lazy = Bplustree_LazySegtree<SumMonoid, A, true, 4>;
  using LazyTraits = Bplustree::AggregateTraits<SumMonoid, A, true, 4>;
  TallTree<Lazy, LazyTraits> tree{1, 2, 3, 4};
  tree.raise(level);
  tree.reverse();
  tree.all_apply(10);
  tree.apply(1, 3, 2);
  // [14, 15, 14, 11]
  assert(tree.prod(0, 4) == 54);
  assert(tree.prod(1, 3) == 29);
  assert(tree.reverse_prod(1, 4) == 40);
  assert(tree.max_right(1, [](long long x) { return x <= 29; }) == 3);
  assert(tree.min_left(3, [](long long x) { return x <= 29; }) == 1);
  assert(tree.get(0) == 14 && tree.get(3) == 11);

  using Set = Bplustree_Set<long long, SetType::Set, std::less<long long>, 4>;
  using SetTraits = Bplustree::SetTraits<long long, 4>;
  const std::array<long long, 4> keys{1, 3, 5, 7};
  TallTree<Set, SetTraits> set(keys.begin(), keys.end());
  set.raise(level);
  for (long long key = 0; key <= 8; ++key) {
    const auto expected_l = std::lower_bound(keys.begin(), keys.end(), key);
    const auto expected_r = std::upper_bound(keys.begin(), keys.end(), key);
    const auto actual_l = set.lower_bound(key);
    const auto actual_r = set.upper_bound(key);
    assert(actual_l - set.begin() == expected_l - keys.begin());
    assert(actual_r - set.begin() == expected_r - keys.begin());
  }
  auto it = set.begin();
  for (auto key : keys) {
    assert(*it == key);
    ++it;
  }
  assert(it == set.end());
  for (auto i = keys.rbegin(); i != keys.rend(); ++i) {
    --it;
    assert(*it == *i);
  }
  assert(it == set.begin());
}
}  // namespace

signed main() {
  for (long long level = 1; level <= 32; ++level)
    test_level(static_cast<Bplustree::pos_type>(level));
  test_level(255);
  std::cerr << "passed\n";
}
