#include <iostream>
#include <vector>
#include "graph/kruskal.hpp"

signed main() {
  long long n, m;
  std::cin >> n >> m;
  std::vector<edge<long long>> edges;
  for (long long i = 0; i < m; ++i) {
    long long u, v, w;
    std::cin >> u >> v >> w;
    edges.emplace_back(u, v, w, i);
  }
  const Kruskal k(n, edges);
  std::cout << k.total_cost << '\n';
  for (auto id : k.edge_ids) std::cout << id << ' ';
  std::cout << '\n';
}
