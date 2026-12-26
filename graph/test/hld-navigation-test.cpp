#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <vector>

#include "graph/hld.hpp"

using ll = long long;

void check(const Graph<>& g) {
  const ll n = g.size();
  const HLD hld(g);
  std::vector<ll> parent(n, -2), depth(n);
  for (ll s = 0; s < n; ++s) {
    if (parent[s] != -2) continue;
    std::queue<ll> q;
    q.push(s);
    parent[s] = -1;
    while (!q.empty()) {
      ll v = q.front(); q.pop();
      for (auto e : g[v]) {
        if (parent[e.to] != -2) continue;
        parent[e.to] = v;
        depth[e.to] = depth[v] + 1;
        q.push(e.to);
      }
    }
  }
  for (ll u = 0; u < n; ++u) {
    ll a = u;
    for (ll k = 0; k <= depth[u] + 1; ++k) {
      assert(hld.kth_ancestor(u, k) == a);
      if (a != -1) a = parent[a];
    }
    assert(hld.kth_ancestor(u, -1) == -1);
    assert(hld.kth_ancestor(u, std::numeric_limits<ll>::max()) == -1);
    // BFS from u independently reconstructs every path.
    std::vector<ll> prev(n, -1);
    std::queue<ll> q;
    prev[u] = u;
    q.push(u);
    while (!q.empty()) {
      ll x = q.front(); q.pop();
      for (auto e : g[x]) {
        if (prev[e.to] != -1) continue;
        prev[e.to] = x;
        q.push(e.to);
      }
    }
    for (ll v = 0; v < n; ++v) {
      assert(hld.jump(u, v, -1) == -1);
      assert(hld.jump(u, v, std::numeric_limits<ll>::max()) == -1);
      if (prev[v] == -1) {
        assert(hld.lca(u, v) == -1 && hld.dist(u, v) == -1);
        assert(hld.jump(u, v, 0) == -1);
        continue;
      }
      std::vector<ll> path;
      for (ll x = v; x != u; x = prev[x]) path.push_back(x);
      path.push_back(u);
      std::reverse(path.begin(), path.end());
      ll lca = u, len = static_cast<ll>(path.size()) - 1;
      for (ll k = 0; k <= len; ++k) {
        assert(hld.jump(u, v, k) == path[k]);
        if (depth[path[k]] < depth[lca]) lca = path[k];
      }
      assert(hld.lca(u, v) == lca);
      assert(hld.dist(u, v) == len);
      assert(hld.jump(u, v, len + 1) == -1);
    }
  }
}

signed main() {
  check(Graph<>(0));
  check(Graph<>(1));
  Graph<> chain(40), star(40);
  for (ll i = 1; i < 40; ++i) {
    chain.add_edge(i - 1, i, 5, true);
    star.add_edge(0, i, 0, true);
  }
  check(chain);
  check(star);
  std::mt19937_64 rng(123456);
  for (ll t = 0; t < 100; ++t) {
    Graph<> g(1 + rng() % 40);
    for (ll v = 1; v < g.size(); ++v)
      if (rng() % 4 != 0) g.add_edge(rng() % v, v, rng() % 20, true);
    check(g);
  }
  std::cerr << "HLD navigation tests all passed!\n";
}
