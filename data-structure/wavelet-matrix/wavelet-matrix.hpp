#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>

// Based on eez CP Library (https://28q.github.io/eezCPLibrary/ds/),
// adapted with the author's permission as supplied by the repository owner.

/**
 * @brief 静的整数列に対する Wavelet Matrix
 *
 * 値は long long の全範囲に対応する。添字および順位は 0-indexed、
 * 区間は半開区間 [l, r)。構築後の要素の変更はできない。
 * 最小値からの差を符号なし整数で保持し、必要なビット数 B
 * (0 <= B <= 64) だけ階層を構築する。
 *
 * @par ユースケース
 * 静的な整数列から、任意の半開区間の k 番目に小さい値・出現回数・値域内の要素数を求める。
 * 区間中央値は kth(l,r,(r-l)/2) など、閾値未満の個数は less(l,r,x) を利用する。値の種類が少ないなら座標圧縮版、更新ありなら動的版。
 *
 * 実装例（Verify）: `data-structure/wavelet-matrix/verify/abc489_e.cpp`、`data-structure/wavelet-matrix/verify/lc_range_kth_smallest.cpp`。
 */
class WaveletMatrix {
  template <class Weight>
  friend class WeightedWaveletMatrix;

  using U = std::uint64_t;

  struct Data {
    std::vector<U> words;
    std::vector<long long> pref;
    long long mid = 0;

    // [0, i) に含まれる 1 の個数。i == N のために番兵ワードを持つ。
    long long rank(long long i) const {
      const auto j = i >> 6;
      return pref[j] + std::popcount(words[j] & ((U{1} << (i & 63)) - 1));
    }

    bool bit(long long i) const {
      return (words[i >> 6] >> (i & 63)) & U{1};
    }
  };

  std::vector<Data> levels;
  long long N = 0;
  long long B = 0;
  long long min_value = 0;
  long long max_value = 0;

  U encode(long long x) const {
    // 符号付きの差では LLONG_MIN, LLONG_MAX 間でオーバーフローする。
    return static_cast<U>(x) - static_cast<U>(min_value);
  }

  long long decode(U x) const {
    return std::bit_cast<long long>(x + static_cast<U>(min_value));
  }

  void check_range([[maybe_unused]] long long l,
                   [[maybe_unused]] long long r) const {
    assert(0 <= l && l <= r && r <= N);
  }

 public:
  WaveletMatrix() = default;

  /**
   * @brief 数列 a から構築する
   *
   * ### 計算量
   * 時間 O(N(B+1))、保持メモリ O((N/64+1)B+1) ワード。
   * 一時メモリ O(N) ワード。
   */
  explicit WaveletMatrix(const std::vector<long long>& a) : N(a.size()) {
    if (empty()) return;
    const auto [lo, hi] = std::minmax_element(a.begin(), a.end());
    min_value = *lo;
    max_value = *hi;
    B = std::bit_width(encode(max_value));
    if (B == 0) return;

    levels.resize(B);
    std::vector<U> v(N), tmp(N);
    for (long long i = 0; i < N; ++i) v[i] = encode(a[i]);

    const long long m = (N >> 6) + 1;
    for (long long b = B; b-- > 0;) {
      auto& d = levels[b];
      d.words.resize(m);
      d.pref.resize(m + 1);
      for (long long i = 0; i < N; ++i)
        d.words[i >> 6] |= ((v[i] >> b) & U{1}) << (i & 63);
      for (long long i = 0; i < m; ++i)
        d.pref[i + 1] = d.pref[i] + std::popcount(d.words[i]);
      d.mid = N - d.pref[m];

      if (b == 0) break;
      long long pos[2] = {0, d.mid};
      for (U x : v) tmp[pos[(x >> b) & U{1}]++] = x;
      v.swap(tmp);
    }
  }

  /** @brief 要素数を返す。計算量 O(1)。 */
  long long size() const { return N; }

  /** @brief 空の数列かを返す。計算量 O(1)。 */
  bool empty() const { return N == 0; }

  /**
   * @brief i 番目の要素を返す (0 <= i < N)
   *
   * ### 計算量
   * O(B+1)
   */
  long long operator[](long long i) const {
    assert(0 <= i && i < N);
    U x = 0;
    for (long long b = B; b-- > 0;) {
      const auto& d = levels[b];
      const auto j = d.rank(i);
      if (d.bit(i)) {
        x |= U{1} << b;
        i = d.mid + j;
      } else {
        i -= j;
      }
    }
    return decode(x);
  }

  /**
   * @brief [l, r) の小さい方から k 番目の値 (0 <= k < r-l)
   *
   * ### 計算量
   * O(B+1)
   */
  long long kth(long long l, long long r, long long k) const {
    check_range(l, r);
    assert(0 <= k && k < r - l);
    U x = 0;
    for (long long b = B; b-- > 0;) {
      const auto& d = levels[b];
      const auto i = d.rank(l), j = d.rank(r);
      const auto z = (r - l) - (j - i);
      if (k < z) {
        l -= i;
        r -= j;
      } else {
        k -= z;
        x |= U{1} << b;
        l = d.mid + i;
        r = d.mid + j;
      }
    }
    return decode(x);
  }

  /**
   * @brief [l, r) の大きい方から k 番目の値 (0 <= k < r-l)
   *
   * ### 計算量
   * O(B+1)
   */
  long long kth_largest(long long l, long long r, long long k) const {
    check_range(l, r);
    assert(0 <= k && k < r - l);
    return kth(l, r, (r - l - 1) - k);
  }

  /**
   * @brief [l, r) の x に等しい要素数
   *
   * ### 計算量
   * O(B+1)
   */
  long long count(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r || x < min_value || max_value < x) return 0;
    const U v = encode(x);
    for (long long b = B; b-- > 0 && l < r;) {
      const auto& d = levels[b];
      const auto i = d.rank(l), j = d.rank(r);
      if ((v >> b) & U{1}) {
        l = d.mid + i;
        r = d.mid + j;
      } else {
        l -= i;
        r -= j;
      }
    }
    return r - l;
  }

  /**
   * @brief [l, r) の x 未満の要素数
   *
   * ### 計算量
   * O(B+1)、x が値域外なら O(1)
   */
  long long less(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r || x <= min_value) return 0;
    if (max_value < x) return r - l;
    const U v = encode(x);
    long long ans = 0;
    for (long long b = B; b-- > 0 && l < r;) {
      const auto& d = levels[b];
      const auto i = d.rank(l), j = d.rank(r);
      if ((v >> b) & U{1}) {
        ans += (r - l) - (j - i);
        l = d.mid + i;
        r = d.mid + j;
      } else {
        l -= i;
        r -= j;
      }
    }
    return ans;
  }

  /**
   * @brief [l, r) の x 以下の要素数
   *
   * ### 計算量
   * O(B+1)
   */
  long long less_equal(long long l, long long r, long long x) const {
    check_range(l, r);
    if (x >= max_value) return r - l;
    // x < max_value の場合 x+1 はオーバーフローしない。
    return less(l, r, x + 1);
  }

  /**
   * @brief [l, r) の x より大きい要素数
   *
   * ### 計算量
   * O(B+1)
   */
  long long greater(long long l, long long r, long long x) const {
    return (r - l) - less_equal(l, r, x);
  }

  /**
   * @brief [l, r) の x 以上の要素数
   *
   * ### 計算量
   * O(B+1)
   */
  long long greater_equal(long long l, long long r, long long x) const {
    return (r - l) - less(l, r, x);
  }

  /**
   * @brief [l, r) の x 以上 y 未満の要素数。x >= y なら 0。
   *
   * ### 計算量
   * O(B+1)
   */
  long long freq(long long l, long long r, long long x, long long y) const {
    check_range(l, r);
    return x < y ? less(l, r, y) - less(l, r, x) : 0;
  }

  /**
   * @brief [l, r) の最小値 (l < r)
   *
   * ### 計算量
   * O(B+1)
   */
  long long min(long long l, long long r) const { return kth(l, r, 0); }

  /**
   * @brief [l, r) の最大値 (l < r)
   *
   * ### 計算量
   * O(B+1)
   */
  long long max(long long l, long long r) const {
    return kth_largest(l, r, 0);
  }
};

