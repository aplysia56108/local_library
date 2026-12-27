#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include <vector>
#include "graph/virtual-tree.hpp"

using ll = long long;

void check(const Graph<>& g, const std::vector<ll>& vs) {
  const HLD hld(g);
  const VirtualTree t(hld,vs);
  std::set<ll> selected(vs.begin(),vs.end()), closure = selected;
  for (ll u : selected) for (ll v : selected) {
    ll a = hld.lca(u,v);
    if (a != -1) closure.insert(a);
  }
  assert(t.size() == static_cast<ll>(closure.size()));
  std::set<ll> actual(t.vertices.begin(),t.vertices.end());
  assert(actual == closure);
  std::vector<ll> roots;
  for (ll i = 0; i < t.size(); ++i) {
    ll v = t.vertices[i];
    assert(t.index(v) == i && t.selected[i] == selected.contains(v));
    if (i) assert(hld.index(t.vertices[i-1]) < hld.index(v));
    ll p = hld.parent(v);
    while (p != -1 && !closure.contains(p)) p = hld.parent(p);
    if (p == -1) {
      assert(t.parent[i] == -1 && t.distance[i] == 0);
      roots.push_back(i);
    } else {
      assert(t.parent[i] == t.index(p) && t.parent[i] < i);
      assert(t.distance[i] == hld.dist(p,v));
    }
  }
  assert(t.roots == roots && t.index(-1) == -1);
  for (ll i = 0; i < g.size(); ++i)
    assert((t.index(i) != -1) == closure.contains(i));
}

signed main() {
  check(Graph<>(0),{});
  check(Graph<>(1),{0,0});
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 300; ++t) {
    Graph<> g(1+rng()%70);
    for (ll v = 1; v < g.size(); ++v)
      if (rng()%5) g.add_edge(rng()%v,v,1,true);
    std::vector<ll> vs(rng()%80);
    for (ll& v : vs) v = rng()%g.size();
    check(g,vs);
    check(g,{});
  }
  std::cerr << "Virtual tree tests all passed!\n";
}
