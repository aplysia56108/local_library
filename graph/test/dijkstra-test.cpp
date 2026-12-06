#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include "graph/dijkstra.hpp"

using ll = long long;

void check(const Graph<ll>& g, const std::vector<ll>& starts) {
  const ll inf = Dijkstra<ll>::INF;
  std::vector<ll> expected(g.size(), inf);
  for (ll s : starts) expected[s] = 0;
  // Independent Bellman-Ford reference on small graphs.
  for (ll i = 0; i < g.size(); ++i) {
    bool changed = false;
    for (const auto& adj : g.G) {
      for (const auto& e : adj) {
        if (expected[e.from] == inf) continue;
        const ll nd = expected[e.from] + e.cost;
        if (nd < expected[e.to]) {
          expected[e.to] = nd;
          changed = true;
        }
      }
    }
    if (!changed) break;
  }
  Dijkstra<ll> d(g, starts);
  for (ll v = 0; v < g.size(); ++v) {
    assert(d[v] == expected[v]);
    assert(d.get_cost(v) == expected[v]);
    assert(d.is_reachable(v) == (expected[v] != inf));
    // Bound parent traversal before calling the public path APIs.
    ll steps = 0;
    for (ll u = v; u != -1; u = d.parent[u]) {
      assert(0 <= u && u < g.size());
      assert(++steps <= g.size());
    }
    const auto path = d.get_path(v);
    const auto edges = d.get_edge_path(v);
    if (expected[v] == inf) {
      assert(path.empty() && edges.empty());
      continue;
    }
    assert(!path.empty());
    assert(std::find(starts.begin(), starts.end(), path.front()) != starts.end());
    assert(path.back() == v);
    assert(path.size() == edges.size() + 1);
    ll sum = 0;
    for (std::size_t j = 0; j < edges.size(); ++j) {
      const auto& e = edges[j];
      assert(e.from == path[j] && e.to == path[j + 1]);
      const auto& adj = g[e.from];
      assert(std::any_of(adj.begin(), adj.end(), [&](const auto& a) {
        return a.to == e.to && a.cost == e.cost && a.id == e.id;
      }));
      sum += e.cost;
    }
    assert(sum == expected[v]);
  }
  if (starts.size() == 1) {
    Dijkstra<ll> single(g, starts.front());
    assert(single.dist == expected);
  }
}

int main() {
  Graph<ll> empty(0);
  check(empty, {});
  Graph<ll> isolated(3);
  check(isolated, {0});
  check(isolated, {});
  const std::vector<std::vector<ll>> weights = {
      {0}, {1}, {5}, {0, 1}, {0, 5}, {1, 2}, {0, 1, 2}};
  std::mt19937_64 rng(20261206);
  for (const auto& ws : weights) {
    Graph<ll> g(8);
    for (ll i = 0; i < 5; ++i)
      g.add_edge(i, i + 1, ws[i % ws.size()], true);
    g.add_edge(0, 3, ws.back());
    g.add_edge(0, 3, ws.front());
    g.add_edge(3, 3, ws.front());
    check(g, {0});
    check(g, {0, 5, 0});
    check(g, {});
    for (ll trial = 0; trial < 100; ++trial) {
      Graph<ll> random(12);
      for (ll i = 0; i < 40; ++i) {
        ll u = rng() % 12, v = rng() % 12;
        random.add_edge(u, v, ws[rng() % ws.size()], rng() % 2 == 0);
      }
      check(random, {0});
      check(random, {1, 4, 1});
    }
  }
  // A vertex queued with positive distance is improved by a zero-cost path.
  Graph<ll> zero(5);
  zero.add_edge(0, 1, 5);
  zero.add_edge(0, 2, 0);
  zero.add_edge(2, 1, 0);
  zero.add_edge(1, 2, 0);
  zero.add_edge(1, 3, 5);
  check(zero, {0});
  std::cerr << "dijkstra tests passed\n";
}
