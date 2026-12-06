#pragma once
#include <fstream>
#include <functional>
#include <queue>
#include <random>
#include <utility>
#include <vector>

using ll = long long;
inline constexpr ll inf = (1LL << 30) + (1LL << 60) - 2;

inline int generate(bool grid, bool weighted) {
  const ll side = 1000;
  const ll n = grid ? side * side : 100000;
  const ll m = grid ? 2 * side * (side - 1) : 100000;
  std::ofstream in("in.txt"), out("out.txt");
  if (!in || !out) return 1;
  in << n << ' ' << m << '\n';
  std::vector<std::vector<std::pair<ll, ll>>> adj(n);
  std::mt19937_64 rng(20261206);
  auto add = [&](ll u, ll v) {
    const ll w = !weighted ? 1 : grid ? (rng() % 4 != 0) : (1 + rng() % 1000);
    in << u << ' ' << v << ' ' << w << '\n';
    adj[u].emplace_back(v, w);
    adj[v].emplace_back(u, w);
  };
  if (grid) {
    for (ll r = 0; r < side; ++r)
      for (ll c = 0; c < side; ++c) {
        const ll u = r * side + c;
        if (r + 1 < side) add(u, u + side);
        if (c + 1 < side) add(u, u + 1);
      }
  } else {
    // Random recursive spanning tree plus one extra edge: all vertices reachable.
    for (ll v = 1; v < n; ++v) add(rng() % v, v);
    add(0, n - 1);
  }
  // Independent reference: heap Dijkstra, even for unit and binary weights.
  using P = std::pair<ll, ll>;
  std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
  std::vector<ll> dist(n, inf);
  dist[0] = 0;
  pq.emplace(0, 0);
  while (!pq.empty()) {
    auto [d, u] = pq.top();
    pq.pop();
    if (d != dist[u]) continue;
    for (auto [v, w] : adj[u]) {
      if (d + w < dist[v]) {
        dist[v] = d + w;
        pq.emplace(dist[v], v);
      }
    }
  }
  for (ll d : dist) out << d << '\n';
  return !in || !out;
}
