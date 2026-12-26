#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "graph/rerooting.hpp"

void test_basic() {
  auto add_vertex = [](long long x, long long v) { return x + v + 1; };
  auto add_edge = [](long long x, const auto&) { return x; };

  const Graph<> empty(0);
  assert(rerooting<SumMonoid>(empty, add_vertex, add_edge).empty());

  const Graph<> single(1);
  assert(rerooting<SumMonoid>(single, add_vertex, add_edge) ==
         std::vector<long long>{1});

  Graph<> tree(5);
  for (long long v = 1; v < 5; ++v) tree.add_edge(0, v, 1, true);
  assert(rerooting<SumMonoid>(tree, add_vertex, add_edge, 3) ==
         std::vector<long long>(5, 15));
  std::cerr << "basic tests all passed!\n";
}

void test_distance_sum() {
  using S = std::pair<long long, long long>;
  constexpr auto op = [](S a, S b) -> S {
    return {a.first + b.first, a.second + b.second};
  };
  constexpr auto e = []() -> S { return {0, 0}; };
  // R と S が別の型でも使える。R はデフォルト構築できない。
  struct R {
    S value;
    explicit R(S x) : value(x) {}
  };
  std::mt19937_64 rng(324);
  for (long long n = 1; n <= 25; ++n) {
    for (long long trial = 0; trial < 5; ++trial) {
      Graph<> tree(n);
      std::vector<long long> weights(n);
      for (auto& x : weights) x = rng() % 10;
      for (long long v = 1; v < n; ++v)
        tree.add_edge(rng() % v, v, rng() % 20, true);
      auto add_vertex = [&](S x, long long v) {
        x.first += weights[v];
        return R{x};
      };
      auto add_edge = [](const R& x, const edge<>& ed) -> S {
        return {x.value.first, x.value.second + x.value.first * ed.cost};
      };
      const auto dp = rerooting<S, op, e>(tree, add_vertex, add_edge, n - 1);
      for (long long root = 0; root < n; ++root) {
        std::function<S(long long, long long, long long)> dfs =
            [&](long long v, long long p, long long dist) -> S {
          S ans{weights[v], weights[v] * dist};
          for (const auto& ed : tree[v]) {
            if (ed.to != p) ans = op(ans, dfs(ed.to, v, dist + ed.cost));
          }
          return ans;
        };
        assert(dp[root].value == dfs(root, -1, 0));
      }
    }
  }
  std::cerr << "distance sum tests all passed!\n";
}

void test_noncommutative() {
  using S = std::string;
  constexpr auto op = [](const S& a, const S& b) { return a + b; };
  constexpr auto e = [] { return S{}; };
  std::mt19937_64 rng(123);
  for (long long n = 1; n <= 12; ++n) {
    for (long long trial = 0; trial < 4; ++trial) {
      Graph<> tree(n);
      for (long long v = 1; v < n; ++v) {
        const long long p = rng() % v;
        // 方向ごとに異なる重みを使い、edge の方向も検証する。
        tree.add_edge(p, v, 2 * v, false, v);
        tree.add_edge(v, p, 2 * v + 1, false, v);
      }
      for (long long v = 0; v < n; ++v)
        std::shuffle(tree[v].begin(), tree[v].end(), rng);
      auto add_vertex = [](const S& s, long long v) {
        return "(" + std::to_string(v) + ":" + s + ")";
      };
      auto add_edge = [](const S& s, const edge<>& ed) {
        return "[" + std::to_string(ed.from) + ">" +
               std::to_string(ed.to) + "," + std::to_string(ed.cost) +
               "," + std::to_string(ed.id) + ":" + s + "]";
      };
      std::function<S(long long, long long)> dfs =
          [&](long long v, long long p) -> S {
        S ans;
        for (const auto& ed : tree[v]) {
          if (ed.to == p) continue;
          for (const auto& rev : tree[ed.to]) {
            if (rev.to == v)
              ans += add_edge(dfs(ed.to, v), rev);
          }
        }
        return add_vertex(ans, v);
      };
      for (long long root = 0; root < n; ++root) {
        const auto dp = rerooting<S, op, e>(tree, add_vertex, add_edge, root);
        for (long long v = 0; v < n; ++v) assert(dp[v] == dfs(v, -1));
      }
    }
  }
  std::cerr << "noncommutative tests all passed!\n";
}

int main() {
  test_basic();
  test_distance_sum();
  test_noncommutative();
  std::cerr << "rerooting tests all passed!\n";
}
