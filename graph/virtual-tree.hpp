#pragma once

#include <algorithm>
#include <utility>
#include <vector>

#include "graph/hld.hpp"

/**
 * @brief HLD 上の頂点集合の LCA 閉包を圧縮した補助木（森）。
 *
 * 元の頂点集合と隣接 LCA だけを使い、元の木全体を走査しない。
 * 頂点 ID は HLD index の昇順で再番号付けされ、親の ID は子より小さい。
 * 同じ頂点の重複指定は一つにまとめる。別成分は補助森になる。
 *
 * ### 計算量
 * K を入力頂点数、V を元の森の頂点数として、
 * O(K log(K+2) + K log(V+2)) 時間、O(K) 空間。
 *
 * @par ユースケース
 * クエリごとに木の少数の頂点だけが重要で、全 N 頂点の探索を避けたいときに使う。
 * HLD と選択頂点から LCA を含む補助木を作り、parent と distance（圧縮パスの辺数）を使って DP や距離集約する。
 *
 * 実装例（Verify）: `graph/verify/abc359-g.cpp`。
 */
struct VirtualTree {
  std::vector<long long> vertices; ///< 補助頂点 ID -> 元の頂点
  std::vector<long long> parent; ///< 補助頂点の親 ID（根は -1）
  std::vector<long long> distance; ///< 親からの元の木の辺数（根は0）
  std::vector<bool> selected; ///< 元の入力集合に含まれるか
  std::vector<long long> roots; ///< 補助森の根 ID

 private:
  std::vector<std::pair<long long,long long>> lookup;

 public:
  template <class T>
  VirtualTree(const HLD<T>& hld, std::vector<long long> vs) {
    auto order = [&](long long a, long long b) {return hld.index(a) < hld.index(b);};
    std::sort(vs.begin(),vs.end(),order);
    vs.erase(std::unique(vs.begin(),vs.end()),vs.end());
    vertices = vs;
    const long long k = vs.size();
    for (long long i = 1; i < k; ++i) {
      const long long a = hld.lca(vs[i-1],vs[i]);
      if (a != -1) vertices.push_back(a);
    }
    std::sort(vertices.begin(),vertices.end(),order);
    vertices.erase(std::unique(vertices.begin(),vertices.end()),vertices.end());
    const long long n = vertices.size();
    parent.resize(n,-1);
    distance.resize(n);
    selected.resize(n);
    lookup.reserve(n);
    std::vector<long long> stack;
    long long pos = 0;
    for (long long i = 0; i < n; ++i) {
      const long long v = vertices[i];
      const long long ix = hld.index(v);
      while (!stack.empty()) {
        const auto [l,r] = hld.subtree_range(vertices[stack.back()]);
        if (l <= ix && ix < r) break;
        stack.pop_back();
      }
      if (stack.empty()) roots.push_back(i);
      else {
        parent[i] = stack.back();
        distance[i] = hld.depth(v) - hld.depth(vertices[parent[i]]);
      }
      stack.push_back(i);
      if (pos < k && vs[pos] == v) {
        selected[i] = true;
        ++pos;
      }
      lookup.emplace_back(v,i);
    }
    std::sort(lookup.begin(),lookup.end());
  }

  long long size() const { return vertices.size(); }

  /** @brief 元の頂点 v の補助頂点 ID（存在しなければ -1）。O(log K)。 */
  long long index(long long v) const {
    const auto it = std::lower_bound(lookup.begin(),lookup.end(),
                                      std::pair<long long,long long>{v,-1});
    return it == lookup.end() || it->first != v ? -1 : it->second;
  }
};

using AuxiliaryTree = VirtualTree;
