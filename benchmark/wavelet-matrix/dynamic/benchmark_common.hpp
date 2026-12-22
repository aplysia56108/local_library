#pragma once

#include <chrono>
#include <iostream>
#include <limits>
#include <type_traits>
#include <vector>

#include "data-structure/wavelet-matrix/compressed-dynamic-wavelet-matrix.hpp"
#include "data-structure/wavelet-matrix/dynamic-wavelet-matrix.hpp"

namespace dynamic_wavelet_bench {

enum class Op { build, query, insert, erase, set, mixed };
struct Query { long long t, l, r, x, y; };

template <bool Compressed, bool Wide, Op op, bool Prefix32 = false>
signed benchmark() {
  using Clock = std::chrono::steady_clock;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q, m;
  if (!(std::cin >> n >> q >> m)) return 1;
  std::vector<long long> a(n), universe(m);
  for (auto& x : a) if (!(std::cin >> x)) return 1;
  for (auto& x : universe) if (!(std::cin >> x)) return 1;
  std::vector<Query> queries(q);
  for (auto& [t,l,r,x,y] : queries)
    if (!(std::cin >> t >> l >> r >> x >> y)) return 1;
  std::vector<long long> answers(q);

  const auto build_begin = Clock::now();
  auto wm = [&] {
    using WM = std::conditional_t<Prefix32, DynamicWaveletMatrix32, DynamicWaveletMatrix>;
    using CWM = std::conditional_t<Prefix32, CompressedDynamicWaveletMatrix32, CompressedDynamicWaveletMatrix>;
    if constexpr (Compressed) return CWM(a,universe);
    else if constexpr (Wide) return WM(a);
    else return WM(a,-100000,100000);
  }();
  const auto begin = Clock::now();
  if constexpr (op != Op::build) {
    for (long long i = 0; i < q; ++i) {
      const auto [t,l,r,x,y] = queries[i];
      switch (t) {
        case 0: answers[i] = wm[l]; break;
        case 1: answers[i] = wm.kth(l,r,x); break;
        case 2: answers[i] = wm.freq(l,r,x,y); break;
        case 3: answers[i] = wm.count(l,r,x); break;
        case 4: wm.insert(l,x); answers[i] = 0; break;
        case 5: answers[i] = wm.erase(l); break;
        case 6: answers[i] = wm.set(l,x); break;
        default: return 1;
      }
    }
  }
  const auto end = Clock::now();
  std::cerr << "BENCHMARK_NS="
            << std::chrono::duration_cast<std::chrono::nanoseconds>(
                 end - (op == Op::build ? build_begin : begin)).count() << '\n';
  for (auto x : answers) std::cout << x << '\n';
  for (long long i = 0; i < wm.size(); ++i) std::cout << wm[i] << '\n';
  return 0;
}

}  // namespace dynamic_wavelet_bench
