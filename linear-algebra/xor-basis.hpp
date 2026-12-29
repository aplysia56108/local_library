#pragma once

#include <array>
#include <cassert>
#include <limits>
#include <vector>

/**
 * @brief GF(2) 上の XOR 線形基底。
 * @tparam U 符号なし整数型
 * @tparam Bits 基底に挿入する値のビット幅（1..Uのビット数）
 *
 * @par ユースケース
 * 部分集合の XOR で作れる値の判定、異なる XOR 値の個数、任意の値との XOR の最大/最小化を行う。
 * insert で基底を増やし、contains/max_xor/min_xor を使う。表現可能値の個数は 2^rank（整数型のオーバーフローに注意）。
 *
 * 実装例（Verify）: `linear-algebra/verify/abc283-g.cpp`。
 */
template <class U = unsigned long long,
          long long Bits = std::numeric_limits<U>::digits>
class XorBasis {
  static_assert(std::numeric_limits<U>::is_integer && !std::numeric_limits<U>::is_signed);
  static_assert(1 <= Bits && Bits <= std::numeric_limits<U>::digits);
  std::array<U, Bits> basis{};
  long long rank_ = 0;

 public:
  /** @brief 独立なベクトルの個数。計算量 O(1)。 */
  long long rank() const { return rank_; }

  /**
   * @brief 値 x を挿入し、独立なら true を返す。
   * ### 計算量
   * O(Bits)
   */
  bool insert(U x) {
    if constexpr (Bits < std::numeric_limits<U>::digits)
      assert((x >> Bits) == 0);
    for (long long b = Bits; b-- > 0;) {
      if (!((x >> b) & U{1})) continue;
      if (basis[b] == 0) {
        basis[b] = x;
        ++rank_;
        return true;
      }
      x ^= basis[b];
    }
    return false;
  }

  /** @brief span 内の値との XOR が最小になる値を返す。O(Bits)。 */
  U min_xor(U x = 0) const {
    for (long long b = Bits; b-- > 0;)
      if ((x ^ basis[b]) < x) x ^= basis[b];
    return x;
  }

  /** @brief span 内の値との XOR が最大になる値を返す。O(Bits)。 */
  U max_xor(U x = 0) const {
    for (long long b = Bits; b-- > 0;)
      if ((x ^ basis[b]) > x) x ^= basis[b];
    return x;
  }

  /** @brief x が span に属するか。O(Bits)。 */
  bool contains(U x) const { return min_xor(x) == 0; }

  /**
   * @brief 最高位ビット昇順の掃き出し済み基底を返す。
   * 返り値の i 番目を k の i ビット目に従って XOR すると、
   * span の異なる値を昇順に列挙した際の 0-indexed k 番目となる。
   * ### 計算量
   * O(Bits^2) 時間・O(Bits) 空間
   */
  std::vector<U> reduced_basis() const {
    auto a = basis;
    std::vector<U> res;
    res.reserve(rank_);
    for (long long b = 0; b < Bits; ++b) {
      if (a[b] == 0) continue;
      for (long long j = b + 1; j < Bits; ++j)
        if ((a[j] >> b) & U{1}) a[j] ^= a[b];
      res.push_back(a[b]);
    }
    return res;
  }
};
