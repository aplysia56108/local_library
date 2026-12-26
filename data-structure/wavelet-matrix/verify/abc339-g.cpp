#include <iostream>
#include <vector>

#include "data-structure/wavelet-matrix/weighted-wavelet-matrix.hpp"

signed main() {
  long long n, q;
  std::cin >> n;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  WeightedWaveletMatrix wm(a);
  std::cin >> q;
  long long last = 0;
  while (q--) {
    long long l, r, x;
    std::cin >> l >> r >> x;
    l ^= last; r ^= last; x ^= last;
    last = wm.sum_less_equal(l - 1, r, x);
    std::cout << last << '\n';
  }
}
