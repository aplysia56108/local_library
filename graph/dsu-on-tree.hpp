#pragma once

#include <vector>

#include "graph/hld.hpp"

/**
 * @brief DSU on Tree (sack) で全部分木に対する集約を求める。
 *
 * add(v), erase(v) で頂点の追加・削除、answer(v) で部分木 v の回答を記録する。
 * 開始時と終了時の状態は空。answer(v) 時に含まれる頂点は
 * HLD の根を基準とした v の部分木と正確に一致する。
 * 森にも対応。g と hld は同一の無向木・森に対応すること。
 *
 * ### 計算量
 * O(N log(N+2)) 回の add/erase、O(N) 回の answer、O(N) 追加空間。
 * コールバック自体の計算量を除く。再帰は使わない。
 *
 * @par ユースケース
 * 各頂点の部分木について、色の種類数・最多頻度の色など、単純なモノイド合成では扱いにくい集計を行う。
 * add/erase で集合を保ち answer(v) で部分木の答えを記録する。任意のパスごとの静的クエリは TreeMo と使い分ける。
 *
 * 実装例（Verify）: `graph/verify/cf600e.cpp`。
 */
template <class T, class Add, class Erase, class Answer>
inline void dsu_on_tree(const Graph<T>& g, const HLD<T>& hld, Add&& add,
                        Erase&& erase, Answer&& answer) {
  struct Event {long long v; bool keep, finish;};
  std::vector<Event> stack;
  const long long n = g.size();
  auto range = [&](long long l,long long r,auto& f) {
    for (long long i=l;i<r;++i) f(hld.vertex(i));
  };
  for (long long root=0;root<n;++root) {
    if (hld.parent(root)!=-1) continue;
    stack.push_back({root,false,false});
    while (!stack.empty()) {
      const auto [v,keep,finish] = stack.back();
      stack.pop_back();
      long long heavy=-1;
      for (const auto& e:g[v])
        if (hld.parent(e.to)==v && hld.head(e.to)==hld.head(v)) {
          heavy=e.to; break;
        }
      if (!finish) {
        stack.push_back({v,keep,true});
        if (heavy!=-1) stack.push_back({heavy,true,false});
        for (const auto& e:g[v])
          if (hld.parent(e.to)==v && e.to!=heavy)
            stack.push_back({e.to,false,false});
      } else {
        const auto [l,r] = hld.subtree_range(v);
        add(v);
        const long long begin = l+1+(heavy==-1 ? 0 : hld.subtree_size(heavy));
        range(begin,r,add);
        answer(v);
        if (!keep) range(l,r,erase);
      }
    }
  }
}

/** @brief HLD の前処理も行う版。 */
template <class T, class Add, class Erase, class Answer>
inline void dsu_on_tree(const Graph<T>& g, Add&& add, Erase&& erase,
                        Answer&& answer) {
  const HLD hld(g);
  dsu_on_tree(g,hld,add,erase,answer);
}
