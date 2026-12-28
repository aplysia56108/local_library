#pragma once

#include <algorithm>
#include <cassert>
#include <vector>

#include "algorithm/mo.hpp"
#include "graph/hld.hpp"

/**
 * @brief 木上の静的パスクエリを Mo で処理する（頂点・辺対応）。
 *
 * 2回出入りする Euler Tour 上で出現回数の偶奇を管理し、
 * 必要に応じクエリ回答時のみ LCA を反転する。
 * g は無向の木または森。元の Graph は生存させる。
 * 左右によって意味の異なる集約や点更新には対応しない。
 *
 * ### 計算量
 * 構築 O(V+E) 時間・O(V) 空間。クエリ追加 O(log V)。
 * 実行は長さ2VのMoと同じ端点移動回数に O(Q) のLCA反転を加える。
 *
 * @par ユースケース
 * 木の静的なパスについて、色の種類数・頻度集計など向きに依存しない集合の情報を大量に問い合わせる。
 * add_query(u,v,edges) で頂点/辺を選び、add・erase・answer コールバックで処理する。順序を持つモノイド積やオンライン更新は HLD を検討する。
 *
 * 実装例（Verify）: `graph/verify/spoj-cot2.cpp`。
 */
template <MoOrder Order = MoOrder::Auto, class T = long long>
class TreeMo {
  HLD<T> hld;
  std::vector<long long> enter, exit, euler, extra;
  Mo<Order> mo;

 public:
  explicit TreeMo(const Graph<T>& g)
      : hld(g), enter(g.size()), exit(g.size()), mo(2*g.size()) {
    const long long n = g.size();
    euler.reserve(2*n);
    std::vector<long long> stack;
    for (long long i = 0; i < n; ++i) {
      const long long v = hld.vertex(i);
      const long long p = hld.parent(v);
      while (!stack.empty() && stack.back() != p) {
        exit[stack.back()] = euler.size();
        euler.push_back(stack.back());
        stack.pop_back();
      }
      enter[v] = euler.size();
      euler.push_back(v);
      stack.push_back(v);
    }
    while (!stack.empty()) {
      exit[stack.back()] = euler.size();
      euler.push_back(stack.back());
      stack.pop_back();
    }
  }

  /**
   * @brief パス u-v を登録し、登録番号を返す。
   * @param edges true なら辺クエリ（辺は根側でない端点の頂点番号で表す）。
   * @return 別成分なら -1（登録しない）。
   */
  long long add_query(long long u, long long v, bool edges = false) {
    if (hld.component(u) != hld.component(v)) return -1;
    if (enter[u] > enter[v]) std::swap(u,v);
    const long long a = hld.lca(u,v);
    long long id;
    if (u == a) {
      id = mo.add_query(enter[u],enter[v]+1);
      extra.push_back(edges ? u : -1);
    } else {
      id = mo.add_query(exit[u],enter[v]+1);
      extra.push_back(edges ? -1 : a);
    }
    return id;
  }

  /** @brief 選択されたクエリ順序。Mo の query_order と同じ。 */
  std::vector<long long> query_order(long long block_size = 0) const {
    return mo.query_order(block_size);
  }

  /**
   * @brief add(v), erase(v), answer(id) でパスクエリを処理する。
   * コールバックの状態は開始時に空とする。
   * answer 時は対象頂点（edges=trueなら辺の子側頂点）の集合と一致する。
   * 辺クエリでは過渡状態で根の add/erase が呼ばれる場合があるため、
   * 根に対応するダミーの値を用意すること。
   * 終了時は最後のEuler区間の奇数出現頂点が残る（LCAの一時反転は戻す）。
   */
  template <class Add, class Erase, class Answer>
  void run(Add&& add, Erase&& erase, Answer&& answer,
           long long block_size = 0) const {
    std::vector<bool> active(enter.size());
    auto toggle = [&](long long v) {
      if (active[v]) erase(v);
      else add(v);
      active[v] = !active[v];
    };
    auto move = [&](long long i) { toggle(euler[i]); };
    mo.run(move,move,[&](long long id) {
      const long long a = extra[id];
      if (a != -1) toggle(a);
      answer(id);
      if (a != -1) toggle(a);
    },block_size);
  }
};
