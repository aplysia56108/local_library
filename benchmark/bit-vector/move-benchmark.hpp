#pragma once

#include <chrono>
#include <cstdint>
#include <iostream>
#include <tuple>
#include <vector>

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

namespace bit_vector_move_bench {

template <class BV, bool Fused = true>
signed benchmark() {
  using Clock = std::chrono::steady_clock;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,q;
  if (!(std::cin >> n >> q)) return 1;
  std::vector<std::uint8_t> a(n);
  for (auto& x : a) {
    long long bit;
    if (!(std::cin >> bit)) return 1;
    x = static_cast<std::uint8_t>(bit);
  }
  struct Query { long long from,to; bool value; };
  std::vector<Query> queries(q);
  for (auto& [from,to,value] : queries)
    if (!(std::cin >> from >> to >> value)) return 1;
  BV b(a);
  std::vector<std::tuple<bool,long long,long long>> answers(q);
  const auto begin = Clock::now();
  for (long long i = 0; i < q; ++i) {
    const auto [from,to,value] = queries[i];
    if constexpr (Fused) {
      const auto [old,old_rank,new_rank] = b.move_rank(from,to,value);
      answers[i] = {old,old_rank,new_rank};
    } else if (from == to) {
      const auto [old,rank] = b.set_rank(from,value);
      answers[i] = {old,rank,rank};
    } else {
      const auto [old,rank] = b.erase_rank(from);
      answers[i] = {old,rank,b.insert_rank(to,value)};
    }
  }
  const auto end = Clock::now();
  std::cerr << "BENCHMARK_NS="
            << std::chrono::duration_cast<std::chrono::nanoseconds>(end-begin).count()
            << '\n';
  for (const auto& [old,old_rank,new_rank] : answers)
    std::cout << old << ' ' << old_rank << ' ' << new_rank << '\n';
  for (long long i = 0; i < b.size(); ++i) std::cout << b[i] << '\n';
  return 0;
}

}  // namespace bit_vector_move_bench
