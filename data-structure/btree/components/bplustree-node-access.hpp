#pragma once

/**
 * @file
 * @par ユースケース
 * 内部実装。ノード種類の判定をまとめ、構造操作後に祖先へサイズ差分やメタデータを反映する。
 * Base/Iterator の更新経路を追加する場合に使い、利用者は公開コンテナを経由する。
 */

#include <cassert>
#include <cstddef>
#include <utility>

#include "data-structure/btree/components/bplustree-node.hpp"

namespace Bplustree {

/**
 * @brief Base / Iterator の型付き呼び出し境界と祖先への共通更新。
 * @details
 * 内部ノード ID を BottomNode / UpperNode に一度振り分けた後は
 * CRTP の具象型メンバを静的に呼び出す。
 * Node& は共通フィールド（Traits の metadata を含む）への参照。
 * 具象型の hook や子操作には with() を使う。
 *
 * ### 計算量
 * ID 判定は O(1)。経路更新は O(NodeCapacity * 木の高さ)。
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

  /**
   * @brief 部分木サイズに符号付き差分を反映する（親は更新しない）。
   * ### 計算量
   * O(1)。
   */
  static void change_size(Node& node, std::ptrdiff_t delta) {
    if (delta >= 0) {
      node.size += static_cast<std::size_t>(delta);
    } else {
      const auto removed = static_cast<std::size_t>(-delta);
      assert(node.size >= removed);
      node.size -= removed;
    }
  }

  /**
   * @brief node から根までのメタデータを下から順に再計算する。
   * @details 構造変更時のみサイズ差分と親の sizes を更新する。
   * 点更新は refresh_metadata() のみを呼ぶ。
   * ### 計算量
   * O(NodeCapacity * 木の高さ)。
   */
  template <bool WithSizeDelta, class N>
  static void refresh_path(N& node, std::ptrdiff_t delta = 0) {
    if constexpr (WithSizeDelta) {
      change_size(node, delta);
      node.refresh();
    } else {
      node.refresh_metadata();
    }
    if (node.parent != Pools::null_id) {
      auto& parent = node.get_parent();
      if constexpr (WithSizeDelta) {
        if (delta != 0) parent.sizes[node.position] = node.size;
      }
      refresh_path<WithSizeDelta>(parent, delta);
    }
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
