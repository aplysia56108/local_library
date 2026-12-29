#pragma once

#include <algorithm>
#include <vector>

#include "graph/graph.hpp"

/**
 * @brief 無向グラフの橋・関節点・頂点削除後の連結成分数。
 * @pre 各無向辺は Graph::add_edge(u,v,w,true) のように登録し、
 * 互いに異なる非負 ID を持つ（同じ無向辺の2方向は同一 ID）。
 * 自己ループ、多重辺、非連結、空グラフに対応する。
 * ### 計算量
 * O(V+E) 時間、O(V+E) 空間（橋 ID を含む）
 *
 * @par ユースケース
 * 無向グラフから1本の辺または1頂点を削除すると連結性が変わる場所を特定する。
 * 橋・関節点の判定や、頂点削除後の連結成分数をまとめて求める問題に使う。
 *
 * 実装例（Verify）: `graph/verify/abc075-c.cpp`。
 */
struct Lowlink {
  std::vector<long long> ord, low; ///< DFS 順・到達可能な最小 DFS 順
  std::vector<long long> bridge_ids;
  std::vector<long long> articulation_points;
  std::vector<long long> components_after_removal; ///< v 削除後の全体の成分数
  long long component_count = 0;

  template <class T>
  explicit Lowlink(const Graph<T>& g)
      : ord(g.size(), -1), low(g.size()), components_after_removal(g.size()) {
    const long long n = g.size();
    std::vector<long long> parent(n, -1), pe(n, -1), iter(n), children(n), cuts(n);
    std::vector<long long> stack;
    long long timer = 0;
    for (long long root = 0; root < n; ++root) {
      if (ord[root] != -1) continue;
      ++component_count;
      ord[root] = low[root] = timer++;
      stack.push_back(root);
      while (!stack.empty()) {
        const long long v = stack.back();
        if (iter[v] == static_cast<long long>(g[v].size())) {
          stack.pop_back();
          const long long p = parent[v];
          if (p != -1) {
            low[p] = std::min(low[p], low[v]);
            if (ord[p] < low[v]) bridge_ids.push_back(pe[v]);
            if (ord[p] <= low[v]) ++cuts[p];
          }
          continue;
        }
        const auto& e = g[v][iter[v]++];
        if (e.id == pe[v]) continue;
        const long long u = e.to;
        if (ord[u] != -1) {
          low[v] = std::min(low[v], ord[u]);
          continue;
        }
        ++children[v];
        parent[u] = v;
        pe[u] = e.id;
        ord[u] = low[u] = timer++;
        stack.push_back(u);
      }
    }

    for (long long v = 0; v < n; ++v) {
      const long long pieces = parent[v] == -1 ? children[v] : cuts[v] + 1;
      components_after_removal[v] = component_count - 1 + pieces;
      if (pieces >= 2) articulation_points.push_back(v);
    }
  }
};
