#pragma once

#include <chrono>
#include <iostream>
#include <utility>
#include <vector>

#include "data-structure/integer-set/integer-set.hpp"

namespace integer_set_bench {

enum class Op { insert, erase, lower_bound, access, rank, iterate, mixed };

template <class Set, Op op>
signed benchmark() {
  using Clock = std::chrono::steady_clock;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  if (!(std::cin >> n >> q)) return 1;
  std::vector<long long> init(n);
  for (auto& x : init) if (!(std::cin >> x)) return 1;
  std::vector<std::pair<long long, long long>> queries(q);
  for (auto& [type, x] : queries) if (!(std::cin >> type >> x)) return 1;
  Set s(init.begin(), init.end());
  std::vector<std::pair<long long, long long>> answers(op == Op::iterate ? s.size() : q);
  const auto begin = Clock::now();
  if constexpr (op == Op::iterate) {
    std::size_t j = 0;
    for (const auto& x : s) answers[j++] = {1, x};
  } else {
    for (long long j = 0; j < q; ++j) {
      const auto [type, x] = queries[j];
      // mixed と単一操作で同じ公開 API を使う。単一操作は分岐を定数化する。
      if (op == Op::insert || (op == Op::mixed && type == 0))
        answers[j] = {1, s.insert(x).second};
      else if (op == Op::erase || (op == Op::mixed && (type == 1 || type == 2)))
        answers[j] = {1, static_cast<long long>(s.erase(x, type == 1))};
      else if (op == Op::lower_bound || (op == Op::mixed && type == 3)) {
        const auto it = s.lower_bound(x);
        answers[j] = {it != s.end(), it == s.end() ? 0 : *it};
      } else if (op == Op::access)
        answers[j] = {1, s[x]};
      else if (op == Op::rank)
        answers[j] = {1, s.lower_bound(x) - s.begin()};
      else
        answers[j] = {1, static_cast<long long>(s.count(x))};
    }
  }
  const auto end = Clock::now();
  std::cerr << "BENCHMARK_NS="
            << std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()
            << '\n';
  for (auto [found, x] : answers) std::cout << found << ' ' << x << '\n';
  for (auto x : s) std::cout << x << '\n';
  return 0;
}

}  // namespace integer_set_bench
