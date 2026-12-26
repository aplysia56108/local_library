#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>

#include "graph/dijkstra.hpp"
#include "graph/tree-diameter.hpp"

using ll = long long;

template <class T>
void check(const Graph<T>& g) {
  const TreeDiameter d(g);
  const ll n = g.size();
  if (n == 0) {
    assert(d.a == -1 && d.b == -1 && d.length == T{});
    assert(d.path.empty() && d.dist_a.empty() && d.dist_b.empty());
    return;
  }
  assert(0 <= d.a && d.a < n && 0 <= d.b && d.b < n);
  assert(n == 1 || d.a != d.b);
  assert(d.dist_a == Dijkstra(g, d.a).dist);
  assert(d.dist_b == Dijkstra(g, d.b).dist);
  assert(d.path.front() == d.a && d.path.back() == d.b);
  T total{}, diameter{};
  for (std::size_t i = 1; i < d.path.size(); ++i) {
    ll u = d.path[i - 1], v = d.path[i];
    auto it = std::find_if(g[u].begin(), g[u].end(),
                           [&](const auto& e) { return e.to == v; });
    assert(it != g[u].end());
    total += it->cost;
  }
  std::vector<bool> visited(n);
  for (ll v : d.path) {
    assert(!visited[v]);
    visited[v] = true;
  }
  for (ll v = 0; v < n; ++v) {
    const Dijkstra ans(g, v);
    const T far = *std::max_element(ans.dist.begin(), ans.dist.end());
    assert(far == std::max(d.dist_a[v], d.dist_b[v]));
    diameter = std::max(diameter, far);
  }
  assert(total == diameter && d.length == diameter);
}

signed main() {
  check(Graph<>(0));
  check(Graph<>(1));
  Graph<> star(10), zero(10), chain(10);
  for (ll i = 1; i < 10; ++i) {
    star.add_edge(0, i, 1, true);
    zero.add_edge(i - 1, i, 0, true);
    chain.add_edge(i - 1, i, i, true);
  }
  check(star);
  check(zero);
  check(chain);
  const TreeDiameter tied(star);
  assert(tied.a == 1 && tied.b == 2);
  const TreeDiameter all_zero(zero);
  assert(all_zero.a == 1 && all_zero.b == 0);
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 200; ++t) {
    Graph<> g(1 + rng() % 40);
    for (ll v = 1; v < g.size(); ++v)
      g.add_edge(rng() % v, v, rng() % 8, true);
    check(g);
  }
  std::cerr << "Tree diameter tests all passed!\n";
}
