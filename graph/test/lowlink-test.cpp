#include <algorithm>
#include <cassert>
#include <iostream>
#include <queue>
#include <random>
#include <vector>
#include "graph/lowlink.hpp"

using ll = long long;

ll count_components(const Graph<>& g, ll exclude_v = -1, ll exclude_e = -1) {
  std::vector<bool> used(g.size());
  ll cnt = 0;
  for (ll s = 0; s < g.size(); ++s) {
    if (s == exclude_v || used[s]) continue;
    ++cnt;
    std::queue<ll> q;
    q.push(s);
    used[s] = true;
    while (!q.empty()) {
      ll v = q.front(); q.pop();
      for (auto e : g[v]) {
        if (e.id == exclude_e || e.to == exclude_v || used[e.to]) continue;
        used[e.to] = true;
        q.push(e.to);
      }
    }
  }
  return cnt;
}

void check(const Graph<>& g) {
  const Lowlink l(g);
  const ll c = count_components(g);
  assert(l.component_count == c);
  std::vector<ll> articulation, bridges, ids;
  for (ll v = 0; v < g.size(); ++v) {
    const ll nd = count_components(g, v);
    assert(l.components_after_removal[v] == nd);
    if (nd > c) articulation.push_back(v);
    for (auto e : g[v]) ids.push_back(e.id);
  }
  std::sort(ids.begin(), ids.end());
  ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
  for (ll id : ids)
    if (count_components(g, -1, id) > c) bridges.push_back(id);
  auto actual = l.bridge_ids;
  std::sort(actual.begin(), actual.end());
  assert(actual == bridges);
  assert(l.articulation_points == articulation);
}

signed main() {
  check(Graph<>(0));
  check(Graph<>(1));
  Graph<> g(6);
  g.add_edge(0, 1, 0, true, 100);
  g.add_edge(0, 1, 0, true, 200);
  g.add_edge(1, 2, 0, true, 300);
  g.add_edge(1, 1, 0, true, 1000);
  g.add_edge(3, 4, 0, true, 400);
  check(g);
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 300; ++t) {
    Graph<> g(1 + rng() % 15);
    ll m = rng() % 40;
    for (ll i = 0; i < m; ++i)
      g.add_edge(rng() % g.size(), rng() % g.size(), 1, true, i * 13 + 7);
    check(g);
  }
  // 再帰を使わないため、比較的長い鎖でも同様に動く。
  Graph<> chain(2000);
  for (ll i = 1; i < chain.size(); ++i) chain.add_edge(i - 1, i, 1, true);
  const Lowlink l(chain);
  assert(l.bridge_ids.size() == 1999 && l.articulation_points.size() == 1998);
  std::cerr << "Lowlink tests all passed!\n";
}
