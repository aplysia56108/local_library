// https://atcoder.jp/contests/abc472/tasks/abc472_f
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/area-moments.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  std::cin >> n >> q;
  std::vector<Point<>> p(n);
  for (auto& v : p) std::cin >> v;
  std::vector<ExactAreaMoments> pref(n + 1);
  for (long long i = 0; i < n; ++i)
    pref[i + 1] = pref[i] + ExactAreaMoments::from_edge(p[i], p[(i + 1) % n]);
  std::cout << std::fixed << std::setprecision(15);
  while (q--) {
    long long u, v;
    std::cin >> u >> v;
    --u;
    --v;
    // CCW 頂点 u から v までの辺列 + 閉じる辺 v -> u は
    // u -> v の右側の多角形を囲む。循環区間は累積和の差で取得。
    auto m = u < v ? pref[v] - pref[u] : pref[n] - pref[u] + pref[v];
    m += ExactAreaMoments::from_edge(p[v], p[u]);
    const auto g = m.centroid().value();
    std::cout << g.x << ' ' << g.y << '\n';
  }
}
