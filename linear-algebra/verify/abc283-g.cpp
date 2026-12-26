#include <iostream>
#include "linear-algebra/xor-basis.hpp"

signed main() {
  long long n;
  unsigned long long l, r;
  std::cin >> n >> l >> r;
  XorBasis<> b;
  while (n--) {
    unsigned long long x;
    std::cin >> x;
    b.insert(x);
  }
  const auto v = b.reduced_basis();
  for (auto k = l - 1; k < r; ++k) {
    unsigned long long x = 0;
    for (long long i = 0; i < b.rank(); ++i)
      if ((k >> i) & 1ULL) x ^= v[i];
    std::cout << x << ' ';
  }
  std::cout << '\n';
}
