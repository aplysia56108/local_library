#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include "graph/dijkstra.hpp"
#include "graph/implicit-bfs.hpp"

using ll = long long;

template <bool Weighted>
void check(const Graph<>& g, const std::vector<ll>& starts) {
  const auto expected = Dijkstra(g, starts);
  std::vector<ll> count(g.size());
  auto expand = [&](ll v, auto emit) {
    ++count[v];
    for (const auto& e : g[v]) {
      if constexpr (Weighted) emit(e.to, e.cost);
      else emit(e.to);
    }
  };
  const auto plain = [&] {
    if constexpr (Weighted) return implicit_bfs01(g.size(), starts, expand);
    else return implicit_bfs(g.size(), starts, expand);
  }();
  assert(plain.parent.empty() && plain.dist == expected.dist);
  for (ll c : count) assert(c <= 1);
  std::fill(count.begin(), count.end(), 0);
  const auto res = [&] {
    if constexpr (Weighted) return implicit_bfs01<true>(g.size(), starts, expand);
    else return implicit_bfs<true>(g.size(), starts, expand);
  }();
  assert(res.dist == expected.dist);
  assert(res.parent.size() == res.dist.size());
  for (ll v = 0; v < g.size(); ++v) {
    assert(res[v] == expected[v]);
    assert(res.is_reachable(v) == expected.is_reachable(v));
    assert(count[v] == res.is_reachable(v));
    ll steps = 0;
    for (ll u = v; u != -1; u = res.parent[u])
      assert(++steps <= g.size());
    const auto path = res.get_path(v);
    if (!res.is_reachable(v)) {
      assert(path.empty());
      continue;
    }
    assert(!path.empty() && path.back() == v);
    assert(std::find(starts.begin(), starts.end(), path.front()) != starts.end());
    for (std::size_t i = 1; i < path.size(); ++i) {
      ll a = path[i - 1], b = path[i];
      assert(std::any_of(g[a].begin(), g[a].end(), [&](const auto& e) {
        return e.to == b && res[b] == res[a] + e.cost;
      }));
    }
  }
}

signed main() {
  check<false>(Graph<>(0), {});
  check<true>(Graph<>(0), {});
  Graph<> g(5);
  g.add_edge(0, 1, 1);
  g.add_edge(0, 2, 0);
  g.add_edge(2, 1, 0);
  g.add_edge(1, 2, 0);
  g.add_edge(1, 3, 1);
  check<true>(g, {0});
  check<true>(g, {});
  check<true>(g, {0, 1, 0});
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 150; ++t) {
    Graph<> a(20), b(20);
    for (ll i = 0; i < 80; ++i) {
      ll u = rng() % 20, v = rng() % 20;
      a.add_edge(u, v, 1);
      b.add_edge(u, v, rng() % 2);
    }
    check<false>(a, {0});
    check<false>(a, {4, 5, 4});
    check<true>(b, {0});
    check<true>(b, {4, 5, 4});
  }
  std::cerr << "Implicit BFS tests all passed!\n";
}
