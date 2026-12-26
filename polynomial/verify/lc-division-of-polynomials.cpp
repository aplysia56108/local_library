#include <iostream>
#include "polynomial/formal-power-series.hpp"

signed main() {
  using mint = atcoder::modint998244353;
  long long n, m, x;
  std::cin >> n >> m;
  FPS<mint> f(n), g(m);
  for (auto& v : f) { std::cin >> x; v = x; }
  for (auto& v : g) { std::cin >> x; v = x; }
  const auto [q,r] = f.divmod(g);
  std::cout << q.size() << ' ' << r.size() << '\n';
  for (auto v : q) std::cout << v.val() << ' ';
  std::cout << '\n';
  for (auto v : r) std::cout << v.val() << ' ';
  std::cout << '\n';
}
