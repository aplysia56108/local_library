#pragma once

#include <algorithm>
#include <functional>
#include <vector>

/** @brief 最長増加部分列の計算結果。 */
struct LISResult {
  std::vector<long long> ending_length; ///< 各位置で終わる最長増加部分列の長さ
  std::vector<long long> indices; ///< 最長増加部分列の一例（元の添字列）

  long long length() const { return indices.size(); }
};

/**
 * @brief 最長増加部分列の長さ・各位置の長さ・復元添字を求める。
 * @param strict true: 狭義増加、false: 広義増加
 * @param comp 値の順序を定める strict weak ordering
 * @note 復元される部分列の辞書順最小性は保証しない。
 * ### 計算量
 * O(N log(N+2)) 時間、O(N) 空間
 *
 * @par ユースケース
 * 数列から順序を保って最大個数を選ぶ問題や、並べ替えた点列の増加チェーンに使う。
 * 長さだけでなく LISResult の indices で復元できる。等値を許す非減少列は strict=false。
 *
 * 実装例（Verify）: `algorithm/verify/lc-longest-increasing-subsequence.cpp`。
 */
template <class T, class Compare = std::less<T>>
inline LISResult lis(const std::vector<T>& a, bool strict = true,
                     Compare comp = {}) {
  const long long n = a.size();
  LISResult res;
  res.ending_length.resize(n);
  std::vector<long long> tail, prev(n, -1);
  for (long long i = 0; i < n; ++i) {
    const auto it = strict
        ? std::lower_bound(tail.begin(), tail.end(), i,
                           [&](long long x, long long y) { return comp(a[x], a[y]); })
        : std::upper_bound(tail.begin(), tail.end(), i,
                           [&](long long x, long long y) { return comp(a[x], a[y]); });
    const long long k = it - tail.begin();
    res.ending_length[i] = k + 1;
    if (k > 0) prev[i] = tail[k - 1];
    if (it == tail.end()) tail.push_back(i);
    else *it = i;
  }
  if (!tail.empty()) {
    for (long long v = tail.back(); v != -1; v = prev[v])
      res.indices.push_back(v);
    std::reverse(res.indices.begin(), res.indices.end());
  }
  return res;
}
