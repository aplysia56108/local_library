#pragma once

#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

#include "common/monoid.hpp"
#include "graph/graph.hpp"

/**
 * @brief 全方位木 DP により、すべての頂点を根とした DP 値を求める。
 * @tparam M value_type, op(a, b), e() を持つモノイド。
 * @param g 木（各無向辺に対応する双方向の辺を持つ隣接リスト）。
 * @param add_vertex S 型の隣接部分木の集約値と頂点番号 v から、
 *        v 自身を含めた R 型の DP 値を計算する関数。
 * @param add_edge R 型の DP 値と辺 e (from -> to) から、
 *        e.to 側で集約する S 型の値を計算する関数。
 * @param root 内部の木の探索に使う仮の根（結果には影響しない）。
 * @return 頂点番号順の R 型の DP 値。空グラフの場合は空配列。
 *
 * @details
 * S = M::value_type。op は結合的であれば可換でなくてもよい。
 * 集約順は g[v] の隣接リスト順と一致する。辺のコストと ID は
 * 実際に DP 値が伝播する方向の edge<T> を通じて参照できる。
 * 各関数は同一の入力に同一の結果を返すこと。
 * 空でなければ g は連結かつ閉路のない双方向グラフであること。
 * 再帰は使用しない。
 *
 * ### 計算量
 * 時間 O(N)、追加空間 O(N)（各演算・値のコピーが O(1) の場合）。
 *
 * @par ユースケース
 * 全頂点を根とした場合の最遠距離・部分木DPなど、根を全て試すと O(N^2) になる木DPに使う。
 * 隣接部分木の集約をモノイドにし、頂点の追加を add_vertex、辺を通す変換を add_edge として指定する。
 *
 * 実装例（Verify）: `graph/verify/abc220-f.cpp`、`graph/verify/dp-v.cpp`。
 */
template <class M, class T, class AddVertex, class AddEdge>
inline auto rerooting(const Graph<T>& g, AddVertex add_vertex,
                      AddEdge add_edge, long long root = 0) {
  using S = typename M::value_type;
  using R = std::decay_t<std::invoke_result_t<AddVertex&, const S&, long long>>;

  const long long n = g.size();
  std::vector<R> result;
  if (n == 0) return result;
  assert(0 <= root && root < n);

  // 親が子より先に現れる順序を構築する。
  std::vector<long long> parent(n, -2);
  std::vector<long long> order;
  order.reserve(n);
  parent[root] = -1;
  order.push_back(root);
  for (long long i = 0; i < static_cast<long long>(order.size()); ++i) {
    const long long v = order[i];
    for (const auto& e : g[v]) {
      if (e.to == parent[v]) continue;
      assert(0 <= e.to && e.to < n && parent[e.to] == -2);
      parent[e.to] = v;
      order.push_back(e.to);
    }
  }
  assert(static_cast<long long>(order.size()) == n);

  const S identity = M::e();
  std::vector<S> down(n, identity), up(n, identity);

  // 子から親へ送る部分木 DP を求める（仮の根は送信先がない）。
  for (long long i = n - 1; i > 0; --i) {
    const long long v = order[i];
    S acc = identity;
    const edge<T>* parent_edge = nullptr;
    for (const auto& e : g[v]) {
      if (e.to == parent[v]) {
        parent_edge = &e;
      } else {
        acc = M::op(acc, down[e.to]);
      }
    }
    assert(parent_edge != nullptr);
    down[v] = add_edge(add_vertex(std::as_const(acc), v), *parent_edge);
  }

  // 親から子へ DP を伝播する。累積積のバッファは全頂点で再利用する。
  std::vector<S> prefix;
  for (long long v : order) {
    const auto& edges = g[v];
    prefix.clear();
    prefix.push_back(identity);
    for (const auto& e : edges) {
      const S& val = e.to == parent[v] ? std::as_const(up)[v]
                                       : std::as_const(down)[e.to];
      prefix.push_back(M::op(prefix.back(), val));
    }

    S suffix = identity;
    for (long long i = static_cast<long long>(edges.size()); i-- > 0;) {
      const auto& e = edges[i];
      if (e.to != parent[v]) {
        const S acc = M::op(prefix[i], suffix);
        up[e.to] = add_edge(add_vertex(acc, v), e);
      }
      const S& val = e.to == parent[v] ? std::as_const(up)[v]
                                       : std::as_const(down)[e.to];
      suffix = M::op(val, suffix);
    }
    // down[v] は親が処理済みなので全隣接部分木の集約値で上書きできる。
    down[v] = prefix.back();
  }

  result.reserve(n);
  for (long long v = 0; v < n; ++v)
    result.emplace_back(add_vertex(std::as_const(down)[v], v));
  return result;
}

/**
 * @brief モノイドの値型 S、結合演算 Op、単位元生成 E を直接指定する。
 *
 * ### 計算量
 * 時間 O(N)、追加空間 O(N)（各演算・値のコピーが O(1) の場合）。
 */
template <class S, auto Op, auto E, class T, class AddVertex, class AddEdge>
inline auto rerooting(const Graph<T>& g, AddVertex add_vertex,
                      AddEdge add_edge, long long root = 0) {
  return rerooting<Monoid<S, Op, E>>(g, std::move(add_vertex),
                                    std::move(add_edge), root);
}
