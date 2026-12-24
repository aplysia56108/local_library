#pragma once

#include <cstddef>
#include <utility>

#include "data-structure/btree/components/bplustree-node.hpp"

namespace Bplustree {

// 実験用: 0 は従来の動的下降、1～31 は静的下降の上限。
// 上限を超える木は動的下降へ戻す。Pool の ID / レイアウトに変更はない。
#ifdef BPLUSTREE_STATIC_LEVEL_LIMIT
inline constexpr long long kStaticLevelLimit = BPLUSTREE_STATIC_LEVEL_LIMIT;
#else
inline constexpr long long kStaticLevelLimit = 8;
#endif
static_assert(0 <= kStaticLevelLimit && kStaticLevelLimit < 32);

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
    if constexpr (kStaticLevelLimit == 0) {
      return with(id, [&](auto& node) -> id_type {
        return node.template locate<WithLazy>(index, value_clean);
      });
    } else {
      if (Pools::is_bottom(id))
        return Pools::template get<NodeType::Bottom>(id)
            .template locate<WithLazy, 0>(index, value_clean);
      auto& node = Pools::template get<NodeType::Upper>(id);
      // switch は入口だけ。下降先には Level - 1 をテンプレートで渡す。
      auto locate_level = [&]<long long Level>() -> id_type {
        if constexpr (Level <= kStaticLevelLimit)
          return node.template locate<WithLazy, Level>(index, value_clean);
        else
          return node.template locate<WithLazy>(index, value_clean);
      };
      switch (node.level) {
        case 1: return locate_level.template operator()<1>();
        case 2: return locate_level.template operator()<2>();
        case 3: return locate_level.template operator()<3>();
        case 4: return locate_level.template operator()<4>();
        case 5: return locate_level.template operator()<5>();
        case 6: return locate_level.template operator()<6>();
        case 7: return locate_level.template operator()<7>();
        case 8: return locate_level.template operator()<8>();
        case 9: return locate_level.template operator()<9>();
        case 10: return locate_level.template operator()<10>();
        case 11: return locate_level.template operator()<11>();
        case 12: return locate_level.template operator()<12>();
        case 13: return locate_level.template operator()<13>();
        case 14: return locate_level.template operator()<14>();
        case 15: return locate_level.template operator()<15>();
        case 16: return locate_level.template operator()<16>();
        case 17: return locate_level.template operator()<17>();
        case 18: return locate_level.template operator()<18>();
        case 19: return locate_level.template operator()<19>();
        case 20: return locate_level.template operator()<20>();
        case 21: return locate_level.template operator()<21>();
        case 22: return locate_level.template operator()<22>();
        case 23: return locate_level.template operator()<23>();
        case 24: return locate_level.template operator()<24>();
        case 25: return locate_level.template operator()<25>();
        case 26: return locate_level.template operator()<26>();
        case 27: return locate_level.template operator()<27>();
        case 28: return locate_level.template operator()<28>();
        case 29: return locate_level.template operator()<29>();
        case 30: return locate_level.template operator()<30>();
        case 31: return locate_level.template operator()<31>();
        default: return node.template locate<WithLazy>(index, value_clean);
      }
    }
  }
};

}  // namespace Bplustree
