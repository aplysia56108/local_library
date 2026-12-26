#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "graph/dijkstra.hpp"
#include "graph/warshall-floyd.hpp"

using ll = long long;

void check(const Graph<>& g, const WarshallFloyd<>& f) {
  for (ll v = 0; v < g.size(); ++v) {
    const Dijkstra d(g, v);
    assert(f[v] == d.dist);
  }
}

signed main() {
  WarshallFloyd<> empty(0);
  empty.run();
  assert(empty.dist.empty());
  Graph<> g(4);
  g.add_edge(0, 1, 10);
  g.add_edge(0, 1, 2);
  g.add_edge(1, 2, 3);
  g.add_edge(2, 3, 0);
  WarshallFloyd<> f(g);
  ll count = 0;
  f.run([&](ll k, const auto& d) {
    assert(k == count++);
    if (k == 0) assert(d[0][2] == f.INF);
    if (k == 1) assert(d[0][2] == 5 && d[0][3] == f.INF);
    if (k == 2) assert(d[0][3] == 5);
  });
  assert(count == 4);
  check(g, f);
  f.add_edge(3, 0, 1, true);
  g.add_edge(3, 0, 1, true);
  check(g, f);
  // INF can be near the maximum representable value: avoid overflow.
  constexpr ll inf = std::numeric_limits<ll>::max();
  WarshallFloyd<ll, inf> huge(4);
  huge.add_edge(0, 1, inf - 1);
  huge.add_edge(1, 2, 10);
  huge.run();
  assert(huge[0][1] == inf - 1 && huge[0][2] == inf);
  huge.add_edge(1, 2, 0);
  assert(huge[0][2] == inf - 1);
  huge.add_edge(2, 3, 1);
  assert(huge[0][3] == inf);

  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 100; ++t) {
    const ll n = 1 + rng() % 12;
    Graph<> g(n);
    WarshallFloyd<> f(n);
    for (ll phase = 0; phase < 2; ++phase) {
      if (phase == 1) {
        f.run();
        check(g, f);
      }
      for (ll j = 0; j < 30; ++j) {
        ll u = rng() % n, v = rng() % n, w = rng() % 15;
        bool both = rng() % 2;
        f.add_edge(u, v, w, both);
        g.add_edge(u, v, w, both);
        if (phase == 1) {
          check(g, f);
          WarshallFloyd<> fresh(g);
          fresh.run();
          assert(f.dist == fresh.dist);
        }
      }
    }
  }
  std::cerr << "Warshall-Floyd tests all passed!\n";
}
