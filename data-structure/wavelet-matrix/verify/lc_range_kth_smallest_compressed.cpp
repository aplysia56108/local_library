// https://judge.yosupo.jp/problem/range_kth_smallest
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
    long long l, r, k;
    std::cin >> l >> r >> k;
    std::cout << wm.kth(l, r, k) << '\n';
  }
}
