// verification-helper: PROBLEM https://judge.yosupo.jp/problem/point_set_range_frequency

#include <iostream>
#include <vector>

#include "data-structure/wavelet-matrix/dynamic-wavelet-matrix.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  DynamicWaveletMatrix wm(a, 0, 1000000000);
  while (q--) {
    long long t, l, r, x;
    std::cin >> t >> l >> r;
    if (t == 0) wm.set(l,r);
    else {
      std::cin >> x;
      std::cout << wm.count(l,r,x) << '\n';
    }
  }
}
