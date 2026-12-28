#pragma once

#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>

#include <atcoder/fenwicktree>

/**
 * @brief i < j かつ a[i] > a[j] となる組の個数を返す。
 * 同値は数えない。値の大小は operator< に従う。
 * @pre 異なる値の数が ACL Fenwick Tree の添字型に収まり、
 * 転倒数が long long で表現可能であること。
 * ### 計算量
 * O(N log(N+2)) 時間、O(N) 空間
 *
 * @par ユースケース
 * 隣接交換で整列する最小回数や、順位列の逆転の個数を求めるときに使う。
 * 例えば列 {3,1,2} の転倒数は 2。等しい要素同士は数えない。
 *
 * 実装例（Verify）: `algorithm/verify/abc261-f.cpp`。
 */
template <class T>
inline long long inversion_count(const std::vector<T>& a) {
  auto values = a;
  std::sort(values.begin(), values.end());
  values.erase(std::unique(values.begin(), values.end(), [](const T& x, const T& y) {
    return !(x < y) && !(y < x);
  }), values.end());
  const long long m = values.size();
  assert(m <= std::numeric_limits<signed>::max());
  atcoder::fenwick_tree<long long> bit(m);
  long long ans = 0, seen = 0;
  for (const auto& x : a) {
    const long long k = std::lower_bound(values.begin(), values.end(), x)
                        - values.begin();
    ans += seen - bit.sum(0, k + 1);
    bit.add(k, 1);
    ++seen;
  }
  return ans;
}
