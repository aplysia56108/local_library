// https://judge.yosupo.jp/problem/static_range_frequency
#include <iostream>
#include <vector>

#include "data-structure/wavelet-matrix/compressed-wavelet-matrix.hpp"

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  const CompressedWaveletMatrix wm(a);
  while (q--) {
    long long l, r, x;
    std::cin >> l >> r >> x;
    std::cout << wm.count(l, r, x) << '\n';
  }
}
