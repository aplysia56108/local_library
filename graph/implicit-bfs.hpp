#pragma once

/**
 * @file
 * @par ユースケース
 * グリッド、盤面、ビットマスクなど、隣接状態をその場で列挙できる大きな状態空間の最短路に使う。
 * expand の emit に遷移を渡すため隣接リストが不要。移動コストが0または1なら0-1 BFS版、すべて1なら通常版を選ぶ。
 *
 * 実装例（Verify）: `graph/verify/abc339-d.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <deque>
#include <queue>
#include <utility>
#include <vector>

#include "common/common.hpp"

/**
 * @brief 暗黙 BFS の探索結果
 * @tparam StoreParent true のときだけ経路復元用の親配列を確保する。
 */
template <bool StoreParent = false>
struct ImplicitBFSResult {
  static constexpr long long INF = library_inf;
  std::vector<long long> dist;
  std::vector<long long> parent; ///< StoreParent=false のとき空

  explicit ImplicitBFSResult(long long n) : dist(n, INF) {
    if constexpr (StoreParent) parent.assign(n, -1);
  }

  long long operator[](long long v) const { return dist[v]; }
  bool is_reachable(long long v) const { return dist[v] != INF; }

  /**
   * @brief 始点から v への最短経路（未到達なら空）
   * ### 計算量
   * O(経路上の頂点数 + 1)
   */
  std::vector<long long> get_path(long long v) const requires(StoreParent) {
    if (!is_reachable(v)) return {};
    std::vector<long long> path;
    for (; v != -1; v = parent[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return path;
  }
};

/**
 * @brief 辺を保存せず、多始点 BFS を行う。
 * @param n 状態数。状態 ID は [0,n)。
 * @param starts 始点列（空・重複可）
 * @param expand expand(v, emit) 内で各遷移先 to を emit(to) する。
 * emit は expand 内で同期的に呼び出すこと。
 * ### 計算量
 * O(N+S+E) 時間、O(N) 空間。S は始点数、E は列挙された辺数。
 * expand 自身の追加処理時間・空間を除く。
 */
template <bool StoreParent = false, class Expand>
inline ImplicitBFSResult<StoreParent> implicit_bfs(
    long long n, const std::vector<long long>& starts, Expand&& expand) {
  assert(n >= 0);
  ImplicitBFSResult<StoreParent> res(n);
  std::queue<long long> q;
  for (long long s : starts) {
    assert(0 <= s && s < n);
    if (res.is_reachable(s)) continue;
    res.dist[s] = 0;
    q.push(s);
  }
  while (!q.empty()) {
    const long long v = q.front();
    q.pop();
    expand(v, [&](long long to) {
      assert(0 <= to && to < n);
      if (res.is_reachable(to)) return;
      res.dist[to] = res.dist[v] + 1;
      if constexpr (StoreParent) res.parent[to] = v;
      q.push(to);
    });
  }
  return res;
}

/**
 * @brief 辺を保存せず、多始点 0-1 BFS を行う。
 * @param n 状態数。状態 ID は [0,n)。
 * @param starts 始点列（空・重複可）
 * @param expand expand(v, emit) 内で各遷移を emit(to, cost) する。
 * cost は 0 または 1。emit は expand 内で同期的に呼び出すこと。
 * ### 計算量
 * O(N+S+E) 時間、O(N) 空間。S は始点数、E は列挙された辺数。
 * expand 自身の追加処理時間・空間を除く。
 */
template <bool StoreParent = false, class Expand>
inline ImplicitBFSResult<StoreParent> implicit_bfs01(
    long long n, const std::vector<long long>& starts, Expand&& expand) {
  assert(n >= 0);
  ImplicitBFSResult<StoreParent> res(n);
  std::deque<std::pair<long long, long long>> q;
  for (long long s : starts) {
    assert(0 <= s && s < n);
    if (res.is_reachable(s)) continue;
    res.dist[s] = 0;
    q.emplace_back(0, s);
  }
  while (!q.empty()) {
    const auto [d, v] = q.front();
    q.pop_front();
    if (d != res.dist[v]) continue;
    expand(v, [&](long long to, long long cost) {
      assert(0 <= to && to < n && (cost == 0 || cost == 1));
      const long long nd = d + cost;
      if (nd >= res.dist[to]) return;
      res.dist[to] = nd;
      if constexpr (StoreParent) res.parent[to] = v;
      if (cost == 0) q.emplace_front(nd, to);
      else q.emplace_back(nd, to);
    });
  }
  return res;
}
