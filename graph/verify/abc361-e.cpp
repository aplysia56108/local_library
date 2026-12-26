#include <iostream>

#include "graph/tree-diameter.hpp"

signed main() {
  long long n;
  std::cin >> n;
  Graph<> g(n);
  long long sum = 0;
  for (long long i = 1; i < n; ++i) {
    long long u, v, w;
    std::cin >> u >> v >> w;
    g.add_edge(u - 1, v - 1, w, true);
    sum += w;
  }
  TreeDiameter d(g);
  std::cout << 2 * sum - d.length << '\n';
}
