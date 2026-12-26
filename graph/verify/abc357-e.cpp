#include <iostream>
#include <vector>
#include "graph/functional-graph.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<long long> next(n);
  for (auto& v : next) {
    std::cin >> v;
    --v;
  }
  FunctionalGraph g(next);
  long long ans = 0;
  for (long long v = 0; v < n; ++v) ans += g.reachable_count(v);
  std::cout << ans << '\n';
}
