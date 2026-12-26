#include <iostream>
#include <vector>
#include "graph/dsu-on-tree.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<long long> color(n),freq(n+1),sum(n+1),ans(n);
  for (auto& x:color) std::cin >> x;
  const auto g=read_graph(n);
  long long max_freq=0;
  dsu_on_tree(g,[&](long long v) {
    long long c=color[v], f=freq[c]++;
    if(f)sum[f]-=c;
    sum[f+1]+=c;
    max_freq=std::max(max_freq,f+1);
  },[&](long long v) {
    long long c=color[v],f=freq[c]--;
    sum[f]-=c;
    if(f>1)sum[f-1]+=c;
    if(f==max_freq && sum[f]==0)--max_freq;
  },[&](long long v) {
    ans[v]=sum[max_freq];
  });
  for(auto x:ans)std::cout << x << ' ';
  std::cout << '\n';
}
