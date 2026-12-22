// https://atcoder.jp/contests/abc489/tasks/abc489_e
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

#include "data-structure/wavelet-matrix/wavelet-matrix.hpp"

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, m;
  std::cin >> n >> m;
  std::vector<std::pair<long long, long long>> v(n);
  for (auto& [s, t] : v) {
    std::cin >> s >> t;
    --s;
    t += s;
  }
  std::sort(v.begin(), v.end());
  std::vector<long long> a(n), b(n);
  for (long long i = 0; i < n; ++i) {
    a[i] = v[i].first;
    b[i] = v[i].second;
  }
  const WaveletMatrix wm(b);
  long long ans = 0;
  for (const auto& [s, t] : v) {
    const auto l0 = std::lower_bound(a.begin(), a.end(), s) - a.begin();
    const auto r0 = std::upper_bound(a.begin(), a.end(), t) - a.begin();
    ans += wm.greater_equal(l0, r0, m+s);
    const auto r1 = std::upper_bound(a.begin(), a.end(), t-m) - a.begin();
    ans += wm.greater_equal(0, r1, s);
  }
  std::cout << ans / 2 << '\n';
}
