#include "data-structure/btree/components/bplustree-node.hpp"

#include <cassert>
#include <iostream>

/** @brief Leaf / BottomNode の位置情報と反転・部分木回収を確認する。 */
template <std::size_t Capacity>
void node_structure_test() {
  using Traits = Bplustree::Traits<long long, Capacity>;
  using Pools = Bplustree::NodePools<Traits>;
  Pools::reserve_buffer(Capacity + 2, 4);
  const auto root_id = Pools::make_bottom();
  for (std::size_t i = 0; i < Capacity - 1; ++i)
    assert(!Pools::template get<Bplustree::NodeType::Bottom>(root_id).insert(
        Pools::make_leaf(static_cast<long long>(i + 1)), i));

  auto& root = Pools::template get<Bplustree::NodeType::Bottom>(root_id);
  assert(root.count == Capacity - 1 && root.size == Capacity - 1);
  root.push_reverse();
  root.materialize();
  for (std::size_t i = 0; i < root.count; ++i) {
    const auto leaf_id = root.locate(i);
    assert(Pools::leaves()[leaf_id].get() ==
           static_cast<long long>(Capacity - 1 - i));
    assert(Pools::leaves()[leaf_id].position == i);
    assert(Pools::leaves()[leaf_id].parent == root_id);
  }

  const auto removed_id = root.locate(0);
  assert(!root.erase(0));
  assert(root.count == Capacity - 2);
  assert(Pools::leaves()[root.locate(0)].get() ==
         static_cast<long long>(Capacity - 2));
  assert(Pools::make_leaf(999) == removed_id);
  Pools::recycle(root_id);
  Pools::recycle(removed_id);
  std::cerr << "node structure tests all passed! (capacity=" << Capacity
            << ")\n";
}

/** @brief 2階層の parent / position と再帰的な recycle を確認する。 */
void node_subtree_test() {
  using Traits = Bplustree::Traits<long long, 5>;
  using Pools = Bplustree::NodePools<Traits>;
  Pools::reserve_buffer(5, 4);
  const auto root_id = Pools::make_upper(1);
  const auto child_id = Pools::make_bottom();
  const auto a = Pools::make_leaf(10);
  const auto b = Pools::make_leaf(20);
  auto& child = Pools::template get<Bplustree::NodeType::Bottom>(child_id);
  child.insert(a, 0);
  child.insert(b, 1);
  auto& root = Pools::template get<Bplustree::NodeType::Upper>(root_id);
  root.insert(child_id, 0);

  assert(root.size == 2 && root.locate(0) == a && root.locate(1) == b);
  assert(child.parent == root_id && child.position == 0);

  Pools::recycle(root_id);
  assert(Pools::make_leaf(30) == b);
  const auto reused_a = Pools::make_leaf(40);
  assert(reused_a == a);
  const auto reused_upper = Pools::make_upper(1);
  assert(reused_upper == root_id);
  Pools::recycle(b);
  Pools::recycle(reused_a);
  Pools::recycle(reused_upper);
  std::cerr << "node subtree tests all passed!\n";
}

/** @brief 最小容量4での分割結果と両側の余裕を確認する。 */
void minimum_capacity_split_test() {
  using Traits = Bplustree::Traits<long long, 4>;
  using Pools = Bplustree::NodePools<Traits>;
  static_assert(Traits::kNodeCapacity == 4);
  static_assert(Bplustree::Traits<long long, 255>::kNodeCapacity == 255);

  const auto left_id = Pools::make_bottom();
  for (std::size_t i = 0; i < 4; ++i) {
    const auto leaf_id = Pools::make_leaf(static_cast<long long>(i));
    const bool full = Pools::template get<Bplustree::NodeType::Bottom>(left_id).insert(leaf_id, i);
    assert(full == (i == 3));
  }
  const auto right_id = Pools::template get<Bplustree::NodeType::Bottom>(left_id).split();
  const auto& left = Pools::template get<Bplustree::NodeType::Bottom>(left_id);
  const auto& right = Pools::template get<Bplustree::NodeType::Bottom>(right_id);
  assert(left.count == 2 && left.size == 2);
  assert(right.count == 2 && right.size == 2);
  for (std::size_t i = 0; i < 2; ++i) {
    assert(Pools::leaves()[left.children[i]].get() == static_cast<long long>(i));
    assert(Pools::leaves()[right.children[i]].get() == static_cast<long long>(i + 2));
  }
  Pools::recycle(left_id);
  Pools::recycle(right_id);
  std::cerr << "minimum capacity split test passed!\n";
}

// Upper の分割は子キャッシュ・親 ID・位置も更新する。
template <bool Reserved>
void upper_split_test() {
  // 別 Traits の Pool を使い、非予約版は新規 Upper の確保を伴わせる。
  using Traits = Bplustree::Traits<long long, Reserved ? 7 : 6>;
  using Pools = Bplustree::NodePools<Traits>;
  using Bplustree::NodeType;
  const auto left_id = Pools::make_upper(1);
  for (std::size_t i = 0; i < 4; ++i) {
    const auto child_id = Pools::make_bottom();
    for (std::size_t j = 0; j <= i; ++j) {
      const auto leaf_id = Pools::make_leaf(static_cast<long long>(i * 10 + j));
      Pools::template get<NodeType::Bottom>(child_id).insert(leaf_id, j);
    }
    Pools::template get<NodeType::Upper>(left_id).insert(child_id, i);
  }
  if constexpr (Reserved) Pools::reserve_for_operation(0, 0, 1);
  const auto right_id =
      Pools::template get<NodeType::Upper>(left_id).template split<Reserved>(2);
  const auto& left = Pools::template get<NodeType::Upper>(left_id);
  const auto& right = Pools::template get<NodeType::Upper>(right_id);
  assert(left.count == 2 && left.size == 3);
  assert(right.count == 2 && right.size == 7);
  for (const auto id : {left_id, right_id}) {
    const auto& node = Pools::template get<NodeType::Upper>(id);
    for (std::size_t i = 0; i < node.count; ++i) {
      const auto& child = node.template get_child<NodeType::Bottom>(i);
      assert(child.parent == id && child.position == i);
      assert(node.sizes[i] == child.size && node.counts[i] == child.count);
    }
  }
  Pools::recycle(left_id);
  Pools::recycle(right_id);
}

int main() {
  node_structure_test<4>();
  node_structure_test<8>();
  node_subtree_test();
  minimum_capacity_split_test();
  upper_split_test<false>();
  upper_split_test<true>();
  std::cerr << "All node test cases passed!\n";
}
