#include <iostream>
#include "graph/lowlink.hpp"

signed main() {
  long long n, m;
  std::cin >> n >> m;
  const auto g = read_graph(n, m);
  const Lowlink l(g);
  std::cout << l.bridge_ids.size() << '\n';
}
