#include <iostream>
#include <vector>
#include "graph/virtual-tree.hpp"

signed main() {
  long long n;
  std::cin >> n;
  auto g = read_graph(n);
  HLD hld(g);
  std::vector<std::vector<long long>> groups(n);
  for (long long v = 0; v < n; ++v) {
    long long a; std::cin >> a;
    groups[a-1].push_back(v);
  }
  long long ans = 0;
  for (const auto& vs : groups) {
    if (vs.size() < 2) continue;
    VirtualTree t(hld,vs);
    std::vector<long long> cnt(t.size());
    const long long m = vs.size();
    for (long long i = t.size(); i-- > 0;) {
      cnt[i] += t.selected[i];
      if (t.parent[i] == -1) continue;
      ans += t.distance[i]*cnt[i]*(m-cnt[i]);
      cnt[t.parent[i]] += cnt[i];
    }
  }
  std::cout << ans << '\n';
}
