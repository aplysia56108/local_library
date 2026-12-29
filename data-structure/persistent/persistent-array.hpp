#pragma once

#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "data-structure/persistent/components/arena.hpp"

/**
 * @brief 固定長の完全永続配列。
 * @tparam T 要素型（コピー可能）。
 * @tparam Branching 分岐数（2以上の2の冪）。
 * @details set は元の配列を変更せず、新しいバージョンを返す。
 * コピーは O(1)。同じ初期配列の全バージョンはプールを共有し、
 * 最後のハンドル破棄時に一括解放する。個別ノードの回収はしない。
 *
 * ### 計算量
 * 構築 O(N + B log_B(N+1))、get O(1 + log_B N)、
 * set は償却 O(1 + B log_B N)、追加空間も同じ（B=Branching）。
 *
 * @par ユースケース
 * 過去時点の配列を残したまま任意の版の1要素だけを変更する、分岐する履歴を管理する。
 * set が返した新バージョンを保存して各版の get を呼ぶ。区間集約が必要なら永続セグメント木を選ぶ。
 */
template <class T, std::size_t Branching = 8>
class PersistentArray {
  static_assert(Branching >= 2 && std::has_single_bit(Branching));
  using Id = persistent_detail::Id;
  static constexpr long long bits = std::countr_zero(Branching);
  using Branch = std::array<Id, Branching>;
  struct Leaf { T val; };
  struct Pool {
    persistent_detail::Arena<Branch> branches;
    persistent_detail::Arena<Leaf> leaves;
  };

  std::shared_ptr<Pool> pool = std::make_shared<Pool>();
  long long n = 0, height = 0;
  Id root = 0;

  template <class F>
  void build(F value) {
    if (n == 0) return;
    std::vector<Id> ids;
    ids.reserve(n);
    for (long long i = 0; i < n; ++i)
      ids.push_back(pool->leaves.append({value(i)}));
    while (ids.size() > 1) {
      std::size_t out = 0;
      for (std::size_t i = 0; i < ids.size();) {
        Branch b{};
        for (std::size_t j = 0; j < Branching && i < ids.size(); ++j, ++i)
          b[j] = ids[i];
        ids[out++] = pool->branches.append(b);
      }
      ids.resize(out);
      ++height;
    }
    root = ids.front();
  }

  static std::size_t digit(long long p, long long h) {
    return (static_cast<unsigned long long>(p) >> ((h - 1) * bits)) &
           (Branching - 1);
  }

  Id set_impl(Id id, long long h, long long p, const T& x) const {
    if (h == 0) return pool->leaves.append({x});
    Branch b = pool->branches[id];
    const auto i = digit(p, h);
    b[i] = set_impl(b[i], h - 1, p, x);
    return pool->branches.append(b);
  }

 public:
  PersistentArray() = default;

  /// @brief n 個の x で構築する。
  explicit PersistentArray(long long n, const T& x = T{}) : n(n) {
    assert(n >= 0);
    build([&](long long) { return x; });
  }

  /// @brief 配列から構築する。
  explicit PersistentArray(const std::vector<T>& v) : n(v.size()) {
    build([&](long long i) { return v[i]; });
  }

  long long size() const { return n; }
  bool empty() const { return n == 0; }

  /// @brief p 番目の値を返す。O(1 + log_B N)。
  T get(long long p) const {
    assert(0 <= p && p < n);
    Id id = root;
    for (long long h = height; h > 0; --h)
      id = pool->branches[id][digit(p, h)];
    return pool->leaves[id].val;
  }

  T operator[](long long p) const { return get(p); }

  /// @brief p 番目を x に置換した新バージョンを返す。
  [[nodiscard]] PersistentArray set(long long p, const T& x) const {
    assert(0 <= p && p < n);
    auto res = *this;
    res.root = set_impl(root, height, p, x);
    return res;
  }
};
