// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_frequency

#include <iostream>
#include <vector>

#include "data-structure/wavelet-matrix/compressed-dynamic-wavelet-matrix.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  auto universe = a;
  struct Query { long long t, l, r, x; };
  std::vector<Query> queries(q);
  for (auto& [t,l,r,x] : queries) {
    std::cin >> t >> l >> r;
    if (t == 0) universe.push_back(r);
    else std::cin >> x;
  }
  CompressedDynamicWaveletMatrix wm(a,universe);
  for (const auto& [t,l,r,x] : queries) {
    if (t == 0) wm.set(l,r);
    else std::cout << wm.count(l,r,x) << '\n';
  }
}
