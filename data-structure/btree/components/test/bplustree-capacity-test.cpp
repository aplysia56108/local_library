#include "data-structure/btree/components/bplustree-node.hpp"

#include <cassert>
#include <iostream>

/** @brief 最小容量4での分割結果と両側の余裕を確認する。 */
void minimum_capacity_split_test() {
  using Traits = Bplustree::Traits<long long, 4>;
  using Pools = Bplustree::NodePools<Traits>;
  static_assert(Traits::kNodeCapacity == 4);
  static_assert(Bplustree::Traits<long long, 255>::kNodeCapacity == 255);

  const auto left_id = Pools::make_bottom();
  for (std::size_t i = 0; i < 4; ++i) {
    const auto leaf_id = Pools::make_leaf(static_cast<long long>(i));
    const bool full = Pools::template get<Bplustree::NodeType::Bottom>(left_id)
                          .insert(leaf_id, i);
    assert(full == (i == 3));
  }
  const auto right_id =
      Pools::template get<Bplustree::NodeType::Bottom>(left_id).split();
  const auto& left = Pools::template get<Bplustree::NodeType::Bottom>(left_id);
  const auto& right = Pools::template get<Bplustree::NodeType::Bottom>(right_id);
  assert(left.count == 2 && left.size == 2);
  assert(right.count == 2 && right.size == 2);
  for (std::size_t i = 0; i < 2; ++i) {
    assert(Pools::template get<Bplustree::NodeType::Leaf>(left.children[i]).get() ==
           static_cast<long long>(i));
    assert(Pools::template get<Bplustree::NodeType::Leaf>(right.children[i]).get() ==
           static_cast<long long>(i + 2));
  }
  Pools::recycle(left_id);
  Pools::recycle(right_id);
  std::cerr << "minimum capacity split test passed!\n";
}

int main() {
  minimum_capacity_split_test();
  std::cerr << "All B+tree capacity tests passed!\n";
}
