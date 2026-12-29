#pragma once

#include <cassert>
#include <vector>

/**
 * @brief 全頂点の出次数が 1 の有向グラフを閉路と流入木に分解する。
 *
 * next[v] は [0, N) 内の頂点。空グラフも可。
 * 閉路番号・閉路の開始頂点の具体的な順序には依存しないこと。
 *
 * ### 計算量
 * 構築 O(N) 時間・空間
 *
 * @par ユースケース
 * 全頂点の遷移先が1個のグラフで、閉路への流入距離・到達可能頂点数・最終的に入る閉路を調べる。
 * K回遷移後の特定の頂点だけが必要なら Doubling と組み合わせる。一般の有向グラフには SCC を使う。
 *
 * 実装例（Verify）: `graph/verify/abc357-e.cpp`。
 */
struct FunctionalGraph {
  std::vector<std::vector<long long>> cycles; ///< 各閉路の頂点列（遷移順）
  std::vector<long long> cycle_id; ///< 最終的に到達する閉路の番号
  std::vector<long long> pos; ///< 閉路内での添字（閉路外なら -1）
  std::vector<long long> entry; ///< 最初に到達する閉路上の頂点
  std::vector<long long> depth; ///< 閉路までの辺数（閉路上なら 0）
  std::vector<long long> peel_order; ///< 閉路外の頂点を入次数 0 から除く順序

  explicit FunctionalGraph(const std::vector<long long>& next)
      : cycle_id(next.size(), -1), pos(next.size(), -1),
        entry(next.size(), -1), depth(next.size()) {
    const long long n = next.size();
    std::vector<long long> deg(n);
    for (long long v : next) {
      assert(0 <= v && v < n);
      ++deg[v];
    }
    for (long long v = 0; v < n; ++v)
      if (deg[v] == 0) peel_order.push_back(v);

    for (long long i = 0; i < static_cast<long long>(peel_order.size()); ++i) {
      const long long to = next[peel_order[i]];
      if (--deg[to] == 0) peel_order.push_back(to);
    }

    for (long long v = 0; v < n; ++v) {
      if (deg[v] == 0 || cycle_id[v] != -1) continue;
      const long long id = cycles.size();
      auto& cycle = cycles.emplace_back();
      long long u = v;
      do {
        cycle_id[u] = id;
        pos[u] = cycle.size();
        entry[u] = u;
        cycle.push_back(u);
        u = next[u];
      } while (u != v);
    }

    for (auto it = peel_order.rbegin(); it != peel_order.rend(); ++it) {
      const long long v = *it, to = next[v];
      cycle_id[v] = cycle_id[to];
      entry[v] = entry[to];
      depth[v] = depth[to] + 1;
    }
  }

  /**
   * @brief v から到達できる異なる頂点の個数（v を含む）
   * ### 計算量
   * O(1)
   */
  long long reachable_count(long long v) const {
    return depth[v] + static_cast<long long>(cycles[cycle_id[v]].size());
  }
};
