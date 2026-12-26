// https://atcoder.jp/contests/abc220/tasks/abc220_f
#include <iostream>
#include <utility>

#include "graph/rerooting.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n;
  const auto g = read_graph(n);

  // (頂点数, 距離の総和)
  using S = std::pair<long long, long long>;
  constexpr auto op = [](S a, S b) -> S {
    return {a.first + b.first, a.second + b.second};
  };
  constexpr auto e = []() -> S { return {0, 0}; };
  auto add_vertex = [](S x, long long) -> S {
    return {x.first + 1, x.second};
  };
  auto add_edge = [](S x, const auto&) -> S {
    return {x.first, x.second + x.first};
  };
  const auto ans = rerooting<S, op, e>(g, add_vertex, add_edge);
  for (const auto& x : ans) std::cout << x.second << '\n';
}
