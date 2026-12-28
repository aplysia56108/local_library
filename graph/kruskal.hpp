#pragma once

#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>

#include <atcoder/dsu>

#include "graph/graph.hpp"

/**
 * @brief Kruskal 法で無向グラフの最小全域森を求める。
 * @pre 頂点数が ACL dsu の添字型に収まり、コストの和が T で表現可能。
 * @note 負辺、多重辺、自己ループ、非連結に対応する。
 * ### 計算量
 * O(V + E log(E+2)) 時間、O(V+E) 空間
 *
 * @par ユースケース
 * 辺の選択コストの総和を最小にして全頂点を結ぶ、または全連結成分の最小全域森を求める。
 * 採用辺から解を復元できる。入力が非連結でも森を返すため、1本の全域木が必要なら is_connected を確認する。
 *
 * 実装例（Verify）: `graph/verify/lc-minimum-spanning-tree.cpp`。
 */
template <class T = long long>
struct Kruskal {
  T total_cost{};
  std::vector<edge<T>> edges; ///< 採用辺（コスト昇順）
  std::vector<long long> edge_ids; ///< 採用辺の入力 ID
  long long component_count; ///< 最小全域森の木の個数

  /**
   * @brief 辺リストから構築する。各辺は無向辺として扱う。
   * @note edge.id は入力値をそのまま返す。必要なら入力時に設定する。
   */
  Kruskal(long long n, std::vector<edge<T>> candidates) : component_count(n) {
    assert(0 <= n && n <= std::numeric_limits<signed>::max());
    atcoder::dsu uf(n);
    std::stable_sort(candidates.begin(), candidates.end(),
                     [](const auto& a, const auto& b) { return a.cost < b.cost; });
    for (const auto& e : candidates) {
      if (uf.same(e.from, e.to)) continue;
      uf.merge(e.from, e.to);
      total_cost += e.cost;
      edges.push_back(e);
      edge_ids.push_back(e.id);
      --component_count;
    }
  }

 private:
  static std::vector<edge<T>> collect(const Graph<T>& g) {
    std::vector<edge<T>> res;
    for (long long v = 0; v < g.size(); ++v)
      for (const auto& e : g[v])
        if (v < e.to) res.push_back(e);
    return res;
  }

 public:
  /**
   * @brief 無向 Graph から構築する (add_edge の is_bidirected=true)。
   */
  explicit Kruskal(const Graph<T>& g) : Kruskal(g.size(), collect(g)) {}

  /** @brief 全域木が得られたか。空グラフも true とする。 */
  bool is_connected() const { return component_count <= 1; }
};
