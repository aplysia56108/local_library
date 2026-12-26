#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "polynomial/linear-recurrence.hpp"

signed main() {
  using mint = atcoder::modint998244353;
  long long n,x;
  std::cin >> n;
  std::vector<mint> a(n);
  for (auto& v : a) { std::cin >> x; v=x; }
  const auto c = berlekamp_massey(a);
  std::cout << c.size() << '\n';
  for (auto v : c) std::cout << v.val() << ' ';
  std::cout << '\n';
}
