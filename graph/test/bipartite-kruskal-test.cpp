#include <algorithm>
#include <bit>
#include <cassert>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

#include "graph/bipartite.hpp"
#include "graph/kruskal.hpp"

using ll = long long;

// 小規模の全列挙による独立参照実装。
void check(ll n, const std::vector<edge<ll>>& es) {
  Graph<> g(n);
  for (auto e : es) g.add_edge(e.from, e.to, e.cost, true, e.id);
  const Bipartite b(g);
  bool ok = false;
  for (ll mask = 0; mask < (1LL << n); ++mask) {
    bool valid = true;
    for (auto e : es)
      if (((mask >> e.from) & 1LL) == ((mask >> e.to) & 1LL)) valid = false;
    ok |= valid;
  }
  assert(b.is_bipartite == ok);
  std::vector<std::array<ll, 2>> counts(b.counts.size());
  for (ll v = 0; v < n; ++v) {
    assert(b.color[v] == 0 || b.color[v] == 1);
    ++counts[b.component[v]][b.color[v]];
  }
  assert(counts == b.counts);
  for (auto e : es) {
    assert(b.component[e.from] == b.component[e.to]);
    if (b.component_is_bipartite[b.component[e.from]])
      assert(b.color[e.from] != b.color[e.to]);
  }
  assert(b.is_bipartite == std::all_of(b.component_is_bipartite.begin(),
                                    b.component_is_bipartite.end(), [](bool v) {return v;}));

  ll rank = -1, best = std::numeric_limits<ll>::max();
  for (ll mask = 0; mask < (1LL << es.size()); ++mask) {
    std::vector<ll> label(n);
    std::iota(label.begin(), label.end(), 0);
    ll cnt = 0, cost = 0;
    bool tree = true;
    for (ll i = 0; i < static_cast<ll>(es.size()); ++i) {
      if (!(mask >> i & 1LL)) continue;
      const auto e = es[i];
      const ll a = label[e.from], b = label[e.to];
      if (a == b) { tree = false; break; }
      for (auto& l : label) if (l == a) l = b;
      ++cnt; cost += e.cost;
    }
    if (!tree) continue;
    if (cnt > rank) { rank = cnt; best = cost; }
    else if (cnt == rank) best = std::min(best, cost);
  }
  const Kruskal k(n, es), kg(g);
  for (const auto* ans : {&k, &kg}) {
    assert(ans->total_cost == best);
    assert(ans->component_count == n - rank);
    assert(ans->component_count == static_cast<ll>(b.counts.size()));
    assert(ans->is_connected() == (n - rank <= 1));
    assert(static_cast<ll>(ans->edges.size()) == rank);
    std::vector<ll> label(n);
    std::iota(label.begin(), label.end(), 0);
    ll sum = 0;
    for (ll i = 0; i < rank; ++i) {
      auto e = ans->edges[i];
      assert(ans->edge_ids[i] == e.id);
      const auto& original = es[e.id];
      assert(original.cost == e.cost &&
             ((original.from == e.from && original.to == e.to) ||
              (original.from == e.to && original.to == e.from)));
      ll a = label[e.from], b = label[e.to];
      assert(a != b);
      for (auto& l : label) if (l == a) l = b;
      sum += e.cost;
    }
    assert(sum == best);
  }
}

signed main() {
  check(0, {});
  check(1, {});
  check(2, {{0,0,-10,0},{0,1,3,1},{0,1,-3,2}});
  check(5, {{0,1,1,0},{1,2,1,1},{2,0,1,2},{3,4,1,3}});
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 250; ++t) {
    ll n = 1 + rng() % 7, m = rng() % 10;
    std::vector<edge<ll>> es;
    for (ll i = 0; i < m; ++i)
      es.emplace_back(rng() % n, rng() % n, static_cast<ll>(rng() % 15) - 7, i);
    check(n, es);
  }
  std::cerr << "Bipartite and Kruskal tests all passed!\n";
}
