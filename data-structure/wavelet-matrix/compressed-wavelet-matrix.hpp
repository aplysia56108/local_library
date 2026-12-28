#pragma once

#include <algorithm>
#include <cassert>
#include <vector>

#include "data-structure/wavelet-matrix/wavelet-matrix.hpp"

/**
 * @brief 値を座標圧縮して構築する Wavelet Matrix
 *
 * 値・添字・順位・半開区間の仕様は WaveletMatrix と同じ。
 * 値の大小関係を保ったまま [0, K) に圧縮する。K は異なる値の数。
 * クエリに渡す値と返す値は、いずれも圧縮前の long long。
 *
 * @par ユースケース
 * 更新のない配列で、区間の k 番目の値や値域内の個数を求める。
 * 値の種類数 K に応じて座標圧縮し、元の値でクエリできる。重み和も必要なら WeightedWaveletMatrix、更新ありなら動的版。
 *
 * 実装例（Verify）: `data-structure/wavelet-matrix/verify/lc_range_kth_smallest_compressed.cpp`、`data-structure/wavelet-matrix/verify/lc_static_range_frequency_compressed.cpp`。
 */
class CompressedWaveletMatrix {
  template <class Weight>
  friend class WeightedWaveletMatrix;

  std::vector<long long> values;
  WaveletMatrix wm;

  long long lower_index(long long x) const {
    if (values.empty() || x <= values.front()) return 0;
    if (x > values.back()) return values.size();
    return std::lower_bound(values.begin(), values.end(), x) - values.begin();
  }

  long long upper_index(long long x) const {
    if (values.empty() || x < values.front()) return 0;
    if (x >= values.back()) return values.size();
    return std::upper_bound(values.begin(), values.end(), x) - values.begin();
  }

  std::vector<long long> compress(const std::vector<long long>& a) {
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    // 重複が多い場合、対応表が元の要素数相当の容量を保持しないようにする。
    if (values.size() < values.capacity())
      std::vector<long long>(values).swap(values);

    std::vector<long long> ranks(a.size());
    for (long long i = 0, n = a.size(); i < n; ++i)
      ranks[i] = lower_index(a[i]);
    return ranks;
  }

  void check_range([[maybe_unused]] long long l,
                   [[maybe_unused]] long long r) const {
    assert(0 <= l && l <= r && r <= size());
  }

 public:
  CompressedWaveletMatrix() = default;

  /**
   * @brief 数列 a を座標圧縮して構築する
   *
   * ### 計算量
   * 時間 O(N log(N+2))、保持メモリ O(K + (N/64+1)B+1) ワード。
   * 一時メモリ O(N) ワード。B = ceil(log2(K))（K <= 1 なら 0）。
   */
  explicit CompressedWaveletMatrix(const std::vector<long long>& a)
      : values(a), wm(compress(a)) {}

  /** @brief 要素数を返す。計算量 O(1)。 */
  long long size() const { return wm.size(); }

  /** @brief 空の数列かを返す。計算量 O(1)。 */
  bool empty() const { return wm.empty(); }

  /**
   * @brief i 番目の圧縮前の値 (0 <= i < size())
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long operator[](long long i) const { return values[wm[i]]; }

  /**
   * @brief [l, r) の小さい方から k 番目の値 (0 <= k < r-l)
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long kth(long long l, long long r, long long k) const {
    return values[wm.kth(l, r, k)];
  }

  /**
   * @brief [l, r) の大きい方から k 番目の値 (0 <= k < r-l)
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long kth_largest(long long l, long long r, long long k) const {
    return values[wm.kth_largest(l, r, k)];
  }

  /**
   * @brief [l, r) の x に等しい要素数
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long count(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r) return 0;
    const auto p = lower_index(x);
    if (p == static_cast<long long>(values.size()) || values[p] != x) return 0;
    return wm.count(l, r, p);
  }

  /**
   * @brief [l, r) の x 未満の要素数
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long less(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r) return 0;
    return wm.less(l, r, lower_index(x));
  }

  /**
   * @brief [l, r) の x 以下の要素数
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long less_equal(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r) return 0;
    return wm.less(l, r, upper_index(x));
  }

  /**
   * @brief [l, r) の x より大きい要素数
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long greater(long long l, long long r, long long x) const {
    return (r - l) - less_equal(l, r, x);
  }

  /**
   * @brief [l, r) の x 以上の要素数
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long greater_equal(long long l, long long r, long long x) const {
    return (r - l) - less(l, r, x);
  }

  /**
   * @brief [l, r) の x 以上 y 未満の要素数。x >= y なら 0。
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long freq(long long l, long long r, long long x, long long y) const {
    check_range(l, r);
    if (l == r || x >= y) return 0;
    return wm.freq(l, r, lower_index(x), lower_index(y));
  }

  /**
   * @brief [l, r) の最小値 (l < r)
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long min(long long l, long long r) const { return kth(l, r, 0); }

  /**
   * @brief [l, r) の最大値 (l < r)
   *
   * ### 計算量
   * O(log(K+2))
   */
  long long max(long long l, long long r) const { return kth_largest(l, r, 0); }
};

