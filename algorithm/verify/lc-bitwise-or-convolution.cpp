#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "algorithm/subset.hpp"

signed main() {
  using mint = atcoder::modint998244353;
  long long n, x;
  std::cin >> n;
  std::vector<mint> a(1LL << n), b(a.size());
  for (auto& v : a) { std::cin >> x; v = x; }
  for (auto& v : b) { std::cin >> x; v = x; }
  for (auto v : or_convolution(a, b)) std::cout << v.val() << ' ';
  std::cout << '\n';
}
