#pragma once

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

#include "graph/graph.hpp"

/**
 * @brief 非負重みの無向木の直径を求める。
 * @pre Graph は無向木（空・1 頂点も可）。距離加算が T で表現可能。
 * @note 同距離では始点自身を除く最小番号を選ぶ（1 頂点なら自分自身）。
 * この規則は直径端点の選択に限り、各頂点からの最遠頂点の
 * 番号によるタイブレークを保証するものではない。
 * ### 計算量
 * O(N) 時間・空間
 *
 * @par ユースケース
 * 非負重みの木で最も離れた頂点対や直径を求める。全頂点対で距離計算する必要はない。
 * 木の端点からの距離を使う典型問題や、直径端点を利用する最遠距離の問題に適している。
 *
 * 実装例（Verify）: `graph/verify/abc361-e.cpp`。
 */
template <typename T = long long>
struct TreeDiameter {
  long long a = -1, b = -1; ///< 直径の両端。空木では両方 -1。
  T length{}; ///< 重みの総和（空木なら 0）
  std::vector<T> dist_a, dist_b; ///< 各端点からの距離
  std::vector<long long> path; ///< a から b への頂点列（両端を含む）

 private:
  static long long walk(const Graph<T>& g, long long s,
                        std::vector<T>& dist,
                        std::vector<long long>* parent = nullptr) {
    const long long n = g.size();
    dist.assign(n, T{});
    if (parent) parent->assign(n, -1);
    std::vector<std::pair<long long, long long>> stack;
    stack.emplace_back(s, -1);
    while (!stack.empty()) {
      const auto [v, p] = stack.back();
      stack.pop_back();
      if (parent) (*parent)[v] = p;
      for (const auto& e : g[v]) {
        if (e.to == p) continue;
        assert(e.cost >= T{});
        dist[e.to] = dist[v] + e.cost;
        stack.emplace_back(e.to, v);
      }
    }
    long long far = n == 1 ? s : (s == 0 ? 1 : 0);
    for (long long v = 0; v < n; ++v)
      if (v != s && (dist[far] < dist[v] ||
                     (dist[far] == dist[v] && v < far)))
        far = v;
    return far;
  }

 public:
  explicit TreeDiameter(const Graph<T>& g) {
    if (g.empty()) return;
    // 第1走査用の距離配列を使い回す。
    a = walk(g, 0, dist_a);
    std::vector<long long> parent;
    b = walk(g, a, dist_a, &parent);
    length = dist_a[b];
    walk(g, b, dist_b);
    for (long long v = b; v != -1; v = parent[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
  }
};
