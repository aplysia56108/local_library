#include <iostream>

#include "graph/warshall-floyd.hpp"

signed main() {
  long long n, m;
  std::cin >> n >> m;
  WarshallFloyd<> f(n);
  while (m--) {
    long long u, v, w;
    std::cin >> u >> v >> w;
    f.add_edge(u - 1, v - 1, w);
  }
  long long ans = 0;
  f.run([&](long long, const auto& d) {
    for (const auto& row : d)
      for (auto x : row)
        if (x != f.INF) ans += x;
  });
  std::cout << ans << '\n';
}
