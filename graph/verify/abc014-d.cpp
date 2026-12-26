#include <iostream>
#include "graph/hld.hpp"

signed main() {
  long long n, q;
  std::cin >> n;
  auto g = read_graph(n);
  HLD hld(g);
  std::cin >> q;
  while (q--) {
    long long u, v;
    std::cin >> u >> v;
    std::cout << hld.dist(u - 1, v - 1) + 1 << '\n';
  }
}
