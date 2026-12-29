#pragma once

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

#include "common/common.hpp"
#include "graph/graph.hpp"

/**
 * @brief 非負辺に対する全点対最短路とオンライン辺追加。
 *
 * 非負のコストと 0 を扱える数値型 T を用いる。
 * Inf 未満を有限距離として扱い、Inf 以上の経路長は INF に丸める。
 * run() 前の add_edge は初期辺の登録、run() 後は最短距離の更新。
 * 辺の削除・値上げには対応しない。
 *
 * @par ユースケース
 * 頂点数が小さい非負コストのグラフで全点対の最短距離を求め、後で辺を追加する問題に使う。
 * 最初の run 後も add_edge で距離を更新できる。中継頂点を順に許可する途中状態が欲しければ run のコールバックを使う。
 *
 * 実装例（Verify）: `graph/verify/abc208-d.cpp`。
 */
template <typename T = long long, T Inf = T{library_inf}>
class WarshallFloyd {
 private:
  long long n;
  bool built = false;

  static T sum(T a, T b) {
    // 非負なので INF 未満であると確認してから加算できる。
    if (a == Inf || b == Inf || a >= Inf - b) return Inf;
    return a + b;
  }

 public:
  static constexpr T INF = Inf;
  std::vector<std::vector<T>> dist; ///< 距離行列（利用側での変更は不可）

  /**
   * @brief 対角を0、それ以外を INF に初期化する。
   * ### 計算量
   * O(N^2) 時間・空間
   */
  explicit WarshallFloyd(long long n)
      : n(n), dist(n, std::vector<T>(n, INF)) {
    assert(n >= 0 && T{} < INF);
    for (long long i = 0; i < n; ++i) dist[i][i] = T{};
  }

  /**
   * @brief Graph の方向辺から初期化する（run は別途呼び出す）。
   * ### 計算量
   * O(N^2+E) 時間、O(N^2) 空間
   */
  explicit WarshallFloyd(const Graph<T>& g) : WarshallFloyd(g.size()) {
    for (const auto& adj : g.G)
      for (const auto& e : adj) add_edge(e.from, e.to, e.cost);
  }

  const std::vector<T>& operator[](long long v) const { return dist[v]; }

  /**
   * @brief 全点対最短距離を計算する（構築後に1度だけ呼ぶ）。
   * @param after_k 頂点 0..k を中継点として許可した直後に
   * after_k(k, const 距離行列&) を呼ぶ。
   * ### 計算量
   * O(N^3) 時間、O(1) 追加空間（コールバックを除く）
   */
  template <class AfterK>
  void run(AfterK&& after_k) {
    assert(!built);
    for (long long k = 0; k < n; ++k) {
      for (long long i = 0; i < n; ++i) {
        if (dist[i][k] == INF) continue;
        for (long long j = 0; j < n; ++j)
          dist[i][j] = std::min(dist[i][j], sum(dist[i][k], dist[k][j]));
      }
      after_k(k, std::as_const(dist));
    }
    built = true;
  }

  /** @brief 各段階のコールバックなしで全点対最短距離を計算する。 */
  void run() { run([](long long, const auto&) {}); }

  /**
   * @brief 辺 u -> v（is_bidirected=true なら無向辺）を追加する。
   * @pre 0 <= w < INF。多重辺・自己ループ可。
   * ### 計算量
   * run 前 O(1)、run 後 O(N^2) 時間・O(N) 追加空間
   */
  void add_edge(long long u, long long v, T w, bool is_bidirected = false) {
    assert(T{} <= w && w < INF);
    if (!built) {
      dist[u][v] = std::min(dist[u][v], w);
      if (is_bidirected) dist[v][u] = std::min(dist[v][u], w);
      return;
    }
    const bool forward = w < dist[u][v];
    const bool backward = is_bidirected && w < dist[v][u];
    if (!forward && !backward) return;

    // 追加前の両端への距離と両端からの距離だけを退避する。
    std::vector<T> to_u, from_v, to_v, from_u;
    if (forward) {
      to_u.resize(n);
      from_v = dist[v];
      for (long long i = 0; i < n; ++i) to_u[i] = dist[i][u];
    }
    if (backward) {
      to_v.resize(n);
      from_u = dist[u];
      for (long long i = 0; i < n; ++i) to_v[i] = dist[i][v];
    }
    for (long long i = 0; i < n; ++i) {
      const T a = forward ? sum(to_u[i], w) : INF;
      const T b = backward ? sum(to_v[i], w) : INF;
      for (long long j = 0; j < n; ++j) {
        if (forward) dist[i][j] = std::min(dist[i][j], sum(a, from_v[j]));
        if (backward) dist[i][j] = std::min(dist[i][j], sum(b, from_u[j]));
      }
    }
  }
};
