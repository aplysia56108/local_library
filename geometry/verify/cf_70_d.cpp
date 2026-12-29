// https://codeforces.com/problemset/problem/70/D
#include <iostream>

#include "geometry/dynamic-convex-hull.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long q;
  std::cin >> q;
  DynamicConvexHull<> h;
  while (q--) {
    long long t;
    Point<> p;
    std::cin >> t >> p;
    if (t == 1)
      h.insert(p);
    else
      std::cout << (h.contains(p) ? "YES" : "NO") << '\n';
  }
}
