#pragma once

#include <array>
#include <queue>
#include <vector>

#include "graph/graph.hpp"

/**
 * @brief 無向グラフの二部判定と成分ごとの二色塗り。
 * @pre g は無向グラフ。空、孤立点、自己ループ、多重辺に対応する。
 * 非二部成分でも探索を最後まで行う（色は探索木上の色）。
 * ### 計算量
 * O(V+E) 時間、O(V) 空間
 *
 * @par ユースケース
 * 無向グラフで隣接頂点を異なる2色に塗れるか、各成分の二色の割当が必要な問題に使う。
 * 二部グラフ判定だけでなく、成分ごとの色の選択肢を数えるときにも color と component を利用できる。
 *
 * 実装例（Verify）: `graph/verify/abc282-d.cpp`。
 */
struct Bipartite {
  bool is_bipartite = true;
  std::vector<long long> color; ///< 各頂点の色 (0,1)
  std::vector<long long> component; ///< 連結成分番号
  std::vector<std::array<long long, 2>> counts; ///< 成分ごとの各色の頂点数
  std::vector<bool> component_is_bipartite;

  template <class T>
  explicit Bipartite(const Graph<T>& g)
      : color(g.size(), -1), component(g.size(), -1) {
    std::queue<long long> q;
    for (long long s = 0; s < g.size(); ++s) {
      if (color[s] != -1) continue;
      const long long id = counts.size();
      counts.push_back({1, 0});
      component_is_bipartite.push_back(true);
      color[s] = 0;
      component[s] = id;
      q.push(s);
      while (!q.empty()) {
        long long v = q.front();
        q.pop();
        for (const auto& e : g[v]) {
          const long long u = e.to;
          if (color[u] == -1) {
            color[u] = color[v] ^ 1;
            component[u] = id;
            ++counts[id][color[u]];
            q.push(u);
          } else if (color[u] == color[v]) {
            component_is_bipartite[id] = is_bipartite = false;
          }
        }
      }
    }
  }
};
