#include <iostream>
#include "polynomial/formal-power-series.hpp"

signed main() {
  using mint = atcoder::modint998244353;
  long long n, x;
  std::cin >> n;
  
  FPS<mint> f(n);
  for (auto& v : f) { std::cin >> x; v = x; }
  const auto g = f.log(n);
  for (auto v : g) std::cout << v.val() << ' ';
  std::cout << '\n';
}
