#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include "graph/functional-graph.hpp"

using ll = long long;

void check(const std::vector<ll>& next) {
  const ll n = next.size();
  const FunctionalGraph g(next);
  std::vector<ll> order(n, -1), seen(n);
  for (ll i = 0; i < static_cast<ll>(g.peel_order.size()); ++i) {
    const ll v = g.peel_order[i];
    assert(order[v] == -1);
    order[v] = i;
    ++seen[v];
    assert(g.pos[v] == -1);
  }
  for (ll id = 0; id < static_cast<ll>(g.cycles.size()); ++id) {
    const auto& c = g.cycles[id];
    assert(!c.empty());
    for (ll p = 0; p < static_cast<ll>(c.size()); ++p) {
      const ll v = c[p];
      ++seen[v];
      assert(next[v] == c[(p + 1) % c.size()]);
      assert(g.cycle_id[v] == id && g.pos[v] == p);
      assert(g.entry[v] == v && g.depth[v] == 0);
    }
  }
  for (ll s = 0; s < n; ++s) {
    assert(seen[s] == 1);
    if (order[s] != -1 && order[next[s]] != -1)
      assert(order[s] < order[next[s]]);
    std::vector<ll> visit(n, -1), path;
    ll v = s;
    while (visit[v] == -1) {
      visit[v] = path.size();
      path.push_back(v);
      v = next[v];
    }
    assert(g.entry[s] == v && g.depth[s] == visit[v]);
    const auto& cycle = g.cycles[g.cycle_id[s]];
    assert(cycle.size() == path.size() - visit[v]);
    assert(g.reachable_count(s) == static_cast<ll>(path.size()));
    for (ll i = visit[v]; i < static_cast<ll>(path.size()); ++i) {
      const ll u = path[i];
      assert(g.cycle_id[u] == g.cycle_id[s]);
      assert(cycle[g.pos[u]] == u);
    }
  }
}

signed main() {
  check({});
  check({0});
  check({1, 0, 1, 1, 2, 5, 5});
  check({1, 2, 3, 4, 0});
  std::mt19937_64 rng(123456);
  for (ll t = 0; t < 300; ++t) {
    const ll n = 1 + rng() % 100;
    std::vector<ll> next(n);
    for (ll& v : next) v = rng() % n;
    check(next);
  }
  std::cerr << "Functional graph tests all passed!\n";
}
