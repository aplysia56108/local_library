#pragma once

/**
 * @file
 * @par ユースケース
 * 集合をビットマスクで表せる小さな N の集合DPで、全ての部分集合・上位集合の寄与をまとめる。
 * subset_zeta は「T ⊆ S」の総和、superset_zeta は逆向き。OR/AND 畳み込みは2集合の合成結果ごとの個数や重みの集計に使う。
 *
 * 実装例（Verify）: `algorithm/verify/lc-bitwise-or-convolution.cpp`。
 */

#include <bit>
#include <cassert>
#include <cstddef>
#include <vector>

/**
 * @brief mask の部分集合を数値の降順で列挙する。
 * @param include_empty true のとき空集合 0 も列挙する。
 * ### 計算量
 * O(2^popcount(mask)) 時間、O(1) 空間（コールバックを除く）
 */
template <class F>
inline void for_each_submask(unsigned long long mask, F&& f,
                             bool include_empty = true) {
  for (auto s = mask;; s = (s - 1) & mask) {
    if (s != 0 || include_empty) f(s);
    if (s == 0) break;
  }
}

namespace subset_detail {
template <bool Superset, bool Inverse, class T>
inline void transform(std::vector<T>& a) {
  const std::size_t n = a.size();
  assert(std::has_single_bit(n));
  for (std::size_t step = 1; step < n; step <<= 1)
    for (std::size_t l = 0; l < n; l += 2 * step)
      for (std::size_t j = l; j < l + step; ++j) {
        const auto from = Superset ? j + step : j;
        const auto to = Superset ? j : j + step;
        if constexpr (Inverse) a[to] -= a[from];
        else a[to] += a[from];
      }
}
} // namespace subset_detail

/**
 * @brief 部分集合ゼータ変換。a[S] = sum_{T subset S} old[T]。
 * @pre 配列長 N は正の2冪。
 * ### 計算量
 * O(N log N) 時間、O(1) 追加空間
 */
template <class T>
inline void subset_zeta(std::vector<T>& a) {
  subset_detail::transform<false, false>(a);
}

/** @brief 部分集合メビウス変換（subset_zeta の逆変換）。O(N log N)。 */
template <class T>
inline void subset_mobius(std::vector<T>& a) {
  subset_detail::transform<false, true>(a);
}

/** @brief 上位集合ゼータ変換。a[S] = sum_{T superset S} old[T]。O(N log N)。 */
template <class T>
inline void superset_zeta(std::vector<T>& a) {
  subset_detail::transform<true, false>(a);
}

/** @brief 上位集合メビウス変換（superset_zeta の逆変換）。O(N log N)。 */
template <class T>
inline void superset_mobius(std::vector<T>& a) {
  subset_detail::transform<true, true>(a);
}

/**
 * @brief OR 畳み込み。c[S] = sum_{i | j = S} a[i] b[j]。
 * @pre a,b は同じ正の2冪長。
 * ### 計算量
 * O(N log N) 時間、O(N) 空間
 */
template <class T>
inline std::vector<T> or_convolution(std::vector<T> a, std::vector<T> b) {
  assert(a.size() == b.size());
  subset_zeta(a);
  subset_zeta(b);
  for (std::size_t i = 0; i < a.size(); ++i) a[i] *= b[i];
  subset_mobius(a);
  return a;
}

/**
 * @brief AND 畳み込み。c[S] = sum_{i & j = S} a[i] b[j]。
 * ### 計算量
 * O(N log N) 時間、O(N) 空間
 */
template <class T>
inline std::vector<T> and_convolution(std::vector<T> a, std::vector<T> b) {
  assert(a.size() == b.size());
  superset_zeta(a);
  superset_zeta(b);
  for (std::size_t i = 0; i < a.size(); ++i) a[i] *= b[i];
  superset_mobius(a);
  return a;
}
