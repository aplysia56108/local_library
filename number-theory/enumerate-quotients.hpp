#pragma once

/**
 * @file
 * @par ユースケース
 * floor(n/i) の値が一定の i の区間にまとめて、巨大な n の和や個数を計算する。
 * for_each_quotient_range は区間ごとの処理、enumerate_quotients は異なる商の一覧が欲しい場合に使う。
 *
 * 実装例（Verify）: `number-theory/verify/lc-enumerate_quotients.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <vector>

/** @brief floor(n / i) が一定となる閉区間 [l, r] とその商 q。 */
struct QuotientRange {
  long long l, r, q;
};

/**
 * @brief 1 <= i <= n における floor(n / i) の極大区間を左から列挙する。
 * @param n 非負整数。n == 0 のときは何もしない。
 * @param f QuotientRange を受け取る関数。
 *
 * ### 計算量
 * O(sqrt(n)) 時間（f の計算量を除く）、O(1) 追加空間。
 */
template <class F>
inline void for_each_quotient_range(long long n, F f) {
  assert(n >= 0);
  for (long long l = 1; l <= n;) {
    const long long q = n / l;
    const long long r = n / q;
    f(QuotientRange{l, r, q});
    if (r == n) break;  // n == LLONG_MAX でも r + 1 が溢れない。
    l = r + 1;
  }
}

/**
 * @brief floor(n / i) の極大区間を i の昇順に返す。
 *
 * ### 計算量
 * O(sqrt(n)) 時間・空間。
 */
inline std::vector<QuotientRange> quotient_ranges(long long n) {
  std::vector<QuotientRange> res;
  for_each_quotient_range(n, [&](QuotientRange r) { res.push_back(r); });
  return res;
}

/**
 * @brief 1 <= i <= n における floor(n / i) の相異なる値を昇順に返す。
 *
 * ### 計算量
 * O(sqrt(n)) 時間・空間。
 */
inline std::vector<long long> enumerate_quotients(long long n) {
  std::vector<long long> res;
  for_each_quotient_range(n, [&](QuotientRange r) { res.push_back(r.q); });
  std::reverse(res.begin(), res.end());
  return res;
}
