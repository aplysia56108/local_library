#include <algorithm>
#include <chrono>
#include <iostream>
#include <queue>
#include <vector>

#include "graph/dijkstra.hpp"

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, m;
  if (!(std::cin >> n >> m)) return 1;
  Graph<long long> g(n);
  for (long long i = 0; i < m; ++i) {
    long long u, v, w;
    if (!(std::cin >> u >> v >> w)) return 1;
    g.add_edge(u, v, w, true);
  }
  const auto begin = std::chrono::steady_clock::now();
  Dijkstra<long long> d(g, 0);
  const auto end = std::chrono::steady_clock::now();
  std::cerr << "BENCHMARK_NS="
            << std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()
            << '\n';
  for (const auto& x : d.dist) std::cout << x << '\n';
}
