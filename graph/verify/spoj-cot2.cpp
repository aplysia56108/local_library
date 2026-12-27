#include <algorithm>
#include <iostream>
#include <vector>
#include "graph/tree-mo.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  auto values = a;
  std::sort(values.begin(),values.end());
  values.erase(std::unique(values.begin(),values.end()),values.end());
  for (auto& x : a) x = std::lower_bound(values.begin(),values.end(),x)-values.begin();
  auto g = read_graph(n);
  TreeMo mo(g);
  for (long long i=0;i<q;++i) {
    long long u,v; std::cin >> u >> v;
    mo.add_query(u-1,v-1);
  }
  std::vector<long long> cnt(values.size()),ans(q);
  long long distinct=0;
  mo.run([&](long long v) {if (++cnt[a[v]]==1) ++distinct;},
         [&](long long v) {if (--cnt[a[v]]==0) --distinct;},
         [&](long long i) {ans[i]=distinct;});
  for (auto x:ans) std::cout << x << '\n';
}
