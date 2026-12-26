#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include "graph/dsu-on-tree.hpp"

using ll = long long;

void check(const Graph<>& g) {
  const HLD hld(g);
  std::vector<ll> seen(g.size());
  std::vector<bool> active(g.size());
  const auto add=[&](ll v) {assert(!active[v]);active[v]=true;};
  const auto erase=[&](ll v) {assert(active[v]);active[v]=false;};
  const auto answer=[&](ll v) {
    ++seen[v];
    for (ll u=0;u<g.size();++u) {
      ll x=u;
      while (x!=-1 && x!=v) x=hld.parent(x);
      assert(active[u]==(x==v));
    }
  };
  dsu_on_tree(g,hld,add,erase,answer);
  for (ll i=0;i<g.size();++i) assert(seen[i]==1 && !active[i]);
  dsu_on_tree(g,add,erase,answer);
  for (ll i=0;i<g.size();++i) assert(seen[i]==2 && !active[i]);
}

signed main() {
  check(Graph<>(0)); check(Graph<>(1));
  std::mt19937_64 rng(1234);
  for (ll t=0;t<150;++t) {
    Graph<> g(1+rng()%100);
    for (ll v=1;v<g.size();++v)
      if(rng()%5)g.add_edge(rng()%v,v,1,true);
    check(g);
  }
  // 再帰なしの長い鎖。
  const ll n=20000;
  Graph<> g(n);
  for (ll v=1;v<n;++v) g.add_edge(v-1,v,1,true);
  ll size=0;
  dsu_on_tree(g,[&](ll){++size;},[&](ll){--size;},[&](ll v){assert(size==n-v);});
  assert(size==0);
  std::cerr << "DSU on tree tests all passed!\n";
}
