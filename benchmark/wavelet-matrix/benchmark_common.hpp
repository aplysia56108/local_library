#pragma once

#include <chrono>
#include <iostream>
#include <vector>

#include "data-structure/wavelet-matrix/wavelet-matrix.hpp"

namespace wavelet_bench {

enum class Operation { build, access, kth, freq };

struct Query {
  long long l, r, x, y;
};

template <Operation op, class WM = WaveletMatrix>
signed benchmark() {
  using Clock = std::chrono::steady_clock;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  long long n, q;
  if (!(std::cin >> n >> q)) return 1;
  std::vector<long long> a(n);
  for (auto& x : a)
    if (!(std::cin >> x)) return 1;

  if constexpr (op == Operation::build) {
    const auto begin = Clock::now();
    const WM wm(a);
    const auto end = Clock::now();
    std::cerr << "BENCHMARK_NS="
              << std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()
              << '\n';
    for (long long i = 0; i < n; ++i) std::cout << wm[i] << '\n';
  } else {
    std::vector<Query> queries(q);
    for (auto& query : queries) {
      if constexpr (op == Operation::access) {
        if (!(std::cin >> query.l)) return 1;
      } else if constexpr (op == Operation::kth) {
        if (!(std::cin >> query.l >> query.r >> query.x)) return 1;
      } else {
        if (!(std::cin >> query.l >> query.r >> query.x >> query.y)) return 1;
      }
    }
    const WM wm(a);
    std::vector<long long> answers(q);
    const auto begin = Clock::now();
    for (long long i = 0; i < q; ++i) {
      const auto& [l,r,x,y] = queries[i];
      if constexpr (op == Operation::access) answers[i] = wm[l];
      else if constexpr (op == Operation::kth) answers[i] = wm.kth(l,r,x);
      else answers[i] = wm.freq(l,r,x,y);
    }
    const auto end = Clock::now();
    std::cerr << "BENCHMARK_NS="
              << std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count()
              << '\n';
    for (auto x : answers) std::cout << x << '\n';
  }
  return 0;
}

}  // namespace wavelet_bench
