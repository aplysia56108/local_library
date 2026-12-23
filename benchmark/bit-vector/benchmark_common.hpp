#pragma once

#include <chrono>
#include <iostream>
#include <utility>
#include <vector>

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

namespace bit_vector_bench {

enum class Op { build, rank, rank_pair, access_rank, select, insert, erase, set, mixed };

struct Query {
  long long type, p, v;
};

template <class BV, Op op>
signed benchmark() {
  using Clock = std::chrono::steady_clock;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  if (!(std::cin >> n >> q)) return 1;
  std::vector<long long> a(n);
  for (auto& b : a) if (!(std::cin >> b)) return 1;
  std::vector<Query> queries(q);
  for (auto& [type,p,v] : queries)
    if (!(std::cin >> type >> p >> v)) return 1;

  BV b;
  if constexpr (op != Op::build) b.assign(a);
  std::vector<std::pair<long long,long long>> answers(q);
  const auto begin = Clock::now();
  if constexpr (op == Op::build) b.assign(a);
  else {
    for (long long i = 0; i < q; ++i) {
      const auto [t,p,v] = queries[i];
      if (op == Op::rank || (op == Op::mixed && t == 0))
        answers[i] = {b.rank1(p),0};
      else if (op == Op::rank_pair || (op == Op::mixed && t == 1))
        answers[i] = b.rank1_pair(p,v);
      else if (op == Op::access_rank || (op == Op::mixed && t == 2))
        answers[i] = b.access_rank(p);
      else if (op == Op::select || (op == Op::mixed && t == 3))
        answers[i] = {b.select1(p),0};
      else if (op == Op::insert || (op == Op::mixed && t == 4))
        answers[i] = {b.insert_rank(p,v != 0),0};
      else if (op == Op::erase || (op == Op::mixed && t == 5))
        answers[i] = b.erase_rank(p);
      else
        answers[i] = b.set_rank(p,v != 0);
    }
  }
  const auto end = Clock::now();
  std::cerr << "BENCHMARK_NS="
            << std::chrono::duration_cast<std::chrono::nanoseconds>(end-begin).count()
            << '\n';
  for (const auto& [x,y] : answers) std::cout << x << ' ' << y << '\n';
  for (long long i = 0; i < b.size(); ++i) std::cout << b[i] << '\n';
  return 0;
}

}  // namespace bit_vector_bench
