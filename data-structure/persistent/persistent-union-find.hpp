#pragma once

#include <cassert>
#include <cstddef>
#include <utility>

#include "data-structure/persistent/persistent-array.hpp"

/**
 * @brief 完全永続 Union Find。union by size を用い、経路圧縮しない。
 * @details merge は新しいバージョンを返す。同一成分の merge は何もしない。
 * ### 計算量
 * 構築 O(N + B log_B(N+1))、leader/same/size(p)/merge は
 * 償却 O((1 + log N) (1 + log_B N) + B log_B N) 以下（B は分岐数）。
 * merge による追加空間は O(1 + B log_B N)。
 *
 * @par ユースケース
 * グラフの辺追加履歴について、現在だけでなく過去の任意の版から連結成分を作り直す問題に使う。
 * merge の戻り値から新しい版を得て、same/size を各版に問い合わせる。通常のオンライン辺追加のみなら非永続 Union Find の方が単純。
 *
 * 実装例（Verify）: `data-structure/persistent/verify/lc_persistent_unionfind.cpp`。
 */
template <std::size_t Branching = 8>
class PersistentUnionFind {
  PersistentArray<long long, Branching> parent_or_size;
  long long count = 0;

 public:
  PersistentUnionFind() = default;
  explicit PersistentUnionFind(long long n) : parent_or_size(n, -1), count(n) {}

  long long size() const { return parent_or_size.size(); }
  bool empty() const { return size() == 0; }
  long long component_count() const { return count; }

  /// @brief p の代表元を返す。
  long long leader(long long p) const {
    assert(0 <= p && p < size());
    while (true) {
      const auto x = parent_or_size.get(p);
      if (x < 0) return p;
      p = x;
    }
  }

  bool same(long long p, long long q) const { return leader(p) == leader(q); }
  long long size(long long p) const { return -parent_or_size.get(leader(p)); }

  /// @brief p, q の成分を結合した新バージョンを返す。
  [[nodiscard]] PersistentUnionFind merge(long long p, long long q) const {
    p = leader(p);
    q = leader(q);
    if (p == q) return *this;
    auto a = parent_or_size.get(p), b = parent_or_size.get(q);
    if (a > b) {
      std::swap(a, b);
      std::swap(p, q);
    }
    auto res = *this;
    res.parent_or_size = parent_or_size.set(p, a + b).set(q, p);
    --res.count;
    return res;
  }
};
