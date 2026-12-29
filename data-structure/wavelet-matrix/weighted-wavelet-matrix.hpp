#pragma once

#include <cassert>
#include <vector>

#include "data-structure/wavelet-matrix/compressed-wavelet-matrix.hpp"

/**
 * @brief 値で絞り込んだ重み和を計算できる静的座標圧縮 Wavelet Matrix
 *
 * a は long long 全域。重み Weight は加減算とゼロ初期化が可能な型。
 * 重みの途中の累積和・差が Weight で表現可能であること。
 * 指定した値の大小で並べ、同値の場合は元の添字順を保つ。
 * 通常の Wavelet Matrix に追加の保持メモリは課さない。
 *
 * @par ユースケース
 * 添字範囲と値の大小・範囲を同時に条件にした重み和、区間内の小さい方から k 個の和を求める。
 * 例えば x 座標順に点を並べて値を y 座標、重みを点の重さとすれば静的な矩形和クエリとして使える。
 *
 * 実装例（Verify）: `data-structure/wavelet-matrix/verify/abc339-g.cpp`。
 */
template <class Weight = long long>
class WeightedWaveletMatrix : private CompressedWaveletMatrix {
  using Base = CompressedWaveletMatrix;
  // pref[b] はビット b で安定分割した直後、pref[B] は元の順序。
  std::vector<std::vector<Weight>> pref{{Weight{}}};

  Weight interval(long long b, long long l, long long r) const {
    return pref[b][r] - pref[b][l];
  }

  void build(std::vector<Weight> w) {
    assert(w.size() == static_cast<std::size_t>(size()));
    const long long B = wm.B, n = size();
    pref.assign(B + 1, std::vector<Weight>(n + 1));
    for (long long i = 0; i < n; ++i)
      pref[B][i + 1] = pref[B][i] + w[i];

    std::vector<Weight> tmp(n);
    for (long long b = B; b-- > 0;) {
      const auto& d = wm.levels[b];
      long long pos[2] = {0, d.mid};
      for (long long i = 0; i < n; ++i)
        tmp[pos[d.bit(i)]++] = w[i];
      w.swap(tmp);
      for (long long i = 0; i < n; ++i)
        pref[b][i + 1] = pref[b][i] + w[i];
    }
  }

  Weight sum_below_rank(long long l, long long r, long long k) const {
    check_range(l, r);
    if (l == r || k <= 0) return Weight{};
    if (k >= static_cast<long long>(values.size())) return sum(l, r);
    Weight ans{};
    for (long long b = wm.B; b-- > 0 && l < r;) {
      const auto& d = wm.levels[b];
      const auto i = d.rank(l), j = d.rank(r);
      if ((k >> b) & 1LL) {
        ans = ans + interval(b, l - i, r - j);
        l = d.mid + i;
        r = d.mid + j;
      } else {
        l -= i;
        r -= j;
      }
    }
    return ans;
  }

 public:
  using Base::size;
  using Base::empty;
  using Base::operator[];
  using Base::kth;
  using Base::kth_largest;
  using Base::count;
  using Base::less;
  using Base::less_equal;
  using Base::greater;
  using Base::greater_equal;
  using Base::freq;
  using Base::min;
  using Base::max;

  WeightedWaveletMatrix() = default;

  /**
   * @brief 各要素に対応する重みを指定して構築する。
   * ### 計算量
   * O(N log(N+2)) 時間、O(N log(K+2)) 重み保持領域。
   * K は異なる値の数。重みの一時領域 O(N)。
   */
  WeightedWaveletMatrix(const std::vector<long long>& a,
                        const std::vector<Weight>& weights) : Base(a) {
    build(weights);
  }

  /** @brief 要素の値自体を重みとして構築する。 */
  explicit WeightedWaveletMatrix(const std::vector<long long>& a) : Base(a) {
    build(std::vector<Weight>(a.begin(), a.end()));
  }

  /** @brief [l,r) の全重み和。計算量 O(1)。 */
  Weight sum(long long l, long long r) const {
    check_range(l, r);
    return interval(wm.B, l, r);
  }

  /** @brief [l,r) の x 未満の値に対応する重み和。O(log(K+2))。 */
  Weight sum_less(long long l, long long r, long long x) const {
    return sum_below_rank(l, r, lower_index(x));
  }

  /** @brief [l,r) の x 以下の値に対応する重み和。O(log(K+2))。 */
  Weight sum_less_equal(long long l, long long r, long long x) const {
    return sum_below_rank(l, r, upper_index(x));
  }

  /** @brief [l,r) の値が [x,y) の重み和。O(log(K+2))。 */
  Weight sum_range(long long l, long long r, long long x, long long y) const {
    check_range(l, r);
    return x < y ? sum_less(l, r, y) - sum_less(l, r, x) : Weight{};
  }

  /**
   * @brief 値の小さい順に先頭 k 個の重み和（0 <= k <= r-l）。
   * 同値なら元の添字の小さい方を先に選ぶ。
   * ### 計算量
   * O(log(K+2))
   */
  Weight sum_smallest(long long l, long long r, long long k) const {
    check_range(l, r);
    assert(0 <= k && k <= r - l);
    if (k == 0) return Weight{};
    if (k == r - l) return sum(l, r);
    Weight ans{};
    for (long long b = wm.B; b-- > 0;) {
      const auto& d = wm.levels[b];
      const auto i = d.rank(l), j = d.rank(r);
      const auto z = (r - l) - (j - i);
      if (k <= z) {
        l -= i;
        r -= j;
      } else {
        ans = ans + interval(b, l - i, r - j);
        k -= z;
        l = d.mid + i;
        r = d.mid + j;
      }
    }
    return ans + interval(0, l, l + k);
  }

  /**
   * @brief 値の大きい順に k 個の重み和（0 <= k <= r-l）。
   * 同値の場合は元の添字の大きい方を先に選ぶ。
   * ### 計算量
   * O(log(K+2))
   */
  Weight sum_largest(long long l, long long r, long long k) const {
    check_range(l, r);
    assert(0 <= k && k <= r - l);
    return sum(l, r) - sum_smallest(l, r, r - l - k);
  }
};
