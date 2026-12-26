// https://atcoder.jp/contests/dp/tasks/dp_v
#include <iostream>

#include "graph/rerooting.hpp"

inline long long mod;

struct ProductMonoid {
  using value_type = long long;
  static long long op(long long a, long long b) { return a * b % mod; }
  static long long e() { return 1; }
};

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n >> mod;
  const auto g = read_graph(n);

  // 各隣接部分木を選ぶか、すべて白にするか。
  const auto ans = rerooting<ProductMonoid>(
      g, [](long long x, long long) { return x; },
      [](long long x, const auto&) { return (x + 1) % mod; });
  for (long long x : ans) std::cout << x << '\n';
}
