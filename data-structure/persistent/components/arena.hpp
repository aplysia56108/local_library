#pragma once

/**
 * @file
 * @par ユースケース
 * 内部実装。永続配列・永続セグメント木で複数バージョンが不変のノードを共有するための追記専用プール。
 * ノード参照が再確保で無効になっても ID は変わらない。append 前後に参照を保持しない設計にする。
 */

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace persistent_detail {

using Id = std::uint32_t;

/**
 * @brief 永続ノードの追記専用プール。ID は再確保後も有効。
 * @details 参照を保持したまま append しないこと。
 * ### 計算量
 * append は償却 O(1)、参照は O(1)（Node のコピー・移動を O(1) とする）。
 */
template <class Node>
class Arena {
  std::vector<Node> nodes;

 public:
  Id append(Node node) {
    if (nodes.size() >= std::numeric_limits<Id>::max())
      throw std::length_error("persistent node pool exhausted");
    const auto id = static_cast<Id>(nodes.size());
    nodes.push_back(std::move(node));
    return id;
  }

  const Node& operator[](Id id) const { return nodes[id]; }
};

}  // namespace persistent_detail
