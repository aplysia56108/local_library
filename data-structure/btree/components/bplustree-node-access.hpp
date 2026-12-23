#pragma once

#include <cstddef>
#include <utility>

#include "data-structure/btree/components/bplustree-node.hpp"

namespace Bplustree {

/**
 * @brief ID だけを保持する Base / Iterator のための型付き呼び出し境界。
 * @details
 * 内部ノード ID を BottomNode / UpperNode に一度振り分けた後は
 * CRTP の具象型メンバを静的に呼び出す。
 * Node& は共通フィールド（Traits の metadata を含む）への参照。
 * 具象型の hook や子操作には with() を使う。
 *
 * ### 計算量
 * 各操作は ID 判定 O(1) と呼び出すノード操作の計算量。
 */
template <class Traits>
struct NodeAccess {
  using Pools = NodePools<Traits>;
  using Node = typename Traits::Node;
  using id_type = typename Pools::id_type;

  template <class Callback>
  static decltype(auto) with(id_type id, Callback&& callback) {
    return Pools::with_node(id, std::forward<Callback>(callback));
  }

  static Node& get(id_type id) {
    return with(id, [](auto& node) -> Node& {
      return node;
    });
  }

  static void push_reverse(id_type id) {
    with(id, [](auto& node) {
      node.push_reverse();
    });
  }

  static void integrate(id_type id) {
    with(id, [](auto& node) {
      node.integrate();
    });
  }

  template <bool WithLazy = false>
  static id_type locate(id_type id, std::size_t index,
                        bool* value_clean = nullptr) {
    return with(id, [&](auto& node) -> id_type {
      return node.template locate<WithLazy>(index, value_clean);
    });
  }
};

}  // namespace Bplustree
