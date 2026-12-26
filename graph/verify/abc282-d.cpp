#include <iostream>
#include "graph/bipartite.hpp"

signed main() {
  long long n, m;
  std::cin >> n >> m;
  const auto g = read_graph(n, m);
  const Bipartite b(g);
  if (!b.is_bipartite) {
    std::cout << 0 << '\n';
    return 0;
  }
  long long ans = n * (n - 1) / 2 - m;
  for (auto c : b.counts)
    for (auto x : c) ans -= x * (x - 1) / 2;
  std::cout << ans << '\n';
}
