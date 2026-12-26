#include <algorithm>
#include <cassert>
#include <iostream>
#include <queue>
#include <random>
#include <vector>
#include "graph/tree-mo.hpp"

using ll = long long;

template <MoOrder Order>
void check(const Graph<>& g, std::mt19937_64& rng) {
  const ll n = g.size();
  const HLD hld(g);
  TreeMo<Order> mo(g);
  std::vector<std::vector<bool>> expected;
  for (ll query = 0; query < 100 && n; ++query) {
    ll u = rng()%n,v = rng()%n;
    bool edges = query%2;
    ll id = mo.add_query(u,v,edges);
    std::vector<ll> prev(n,-1);
    std::queue<ll> q;
    q.push(u); prev[u] = u;
    while (!q.empty()) {
      ll x = q.front(); q.pop();
      for (auto e : g[x]) if (prev[e.to] == -1) {
        prev[e.to] = x; q.push(e.to);
      }
    }
    if (prev[v] == -1) { assert(id == -1); continue; }
    assert(id == static_cast<ll>(expected.size()));
    auto& path = expected.emplace_back(n);
    for (ll x = v;; x=prev[x]) {
      if (!edges) path[x] = true;
      if (x == u) break;
      if (edges) {
        ll p = prev[x];
        path[hld.parent(x) == p ? x : p] = true;
      }
    }
  }
  std::vector<bool> active(n);
  std::vector<ll> seen(expected.size());
  mo.run([&](ll v) {assert(!active[v]); active[v] = true;},
         [&](ll v) {assert(active[v]); active[v] = false;},
         [&](ll id) {assert(active == expected[id]); ++seen[id];});
  for (ll x : seen) assert(x == 1);
}

signed main() {
  std::mt19937_64 rng(1234);
  check<MoOrder::Auto>(Graph<>(0),rng);
  check<MoOrder::Auto>(Graph<>(1),rng);
  for (ll t = 0; t < 100; ++t) {
    Graph<> g(1+rng()%70);
    for (ll v = 1; v < g.size(); ++v)
      if (rng()%5) g.add_edge(rng()%v,v,1,true);
    check<MoOrder::Auto>(g,rng);
    check<MoOrder::Snake>(g,rng);
    check<MoOrder::Hilbert>(g,rng);
  }
  std::cerr << "Tree Mo tests all passed!\n";
}
