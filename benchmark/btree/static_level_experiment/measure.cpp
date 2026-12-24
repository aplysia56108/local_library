// Standalone experiment (not an input/output benchmark case).
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "data-structure/btree/bplustree-vector.hpp"
#include "data-structure/btree/bplustree-lazysegtree.hpp"

#ifndef NODE_CAP
#define NODE_CAP 8
#endif

template <class Tree, bool WithLazy>
void measure(const std::vector<long long>& values,
             const std::vector<std::size_t>& indices, bool mixed) {
  Tree tree(values.begin(), values.end());
  unsigned long long checksum = 0;
  const auto started = std::chrono::steady_clock::now();
  for (std::size_t i = 0; i < indices.size(); ++i) {
    if (mixed && i % 1024 == 0) {
      tree.reverse();
      if constexpr (WithLazy) tree.all_apply(1);
    }
    checksum += tree.get(indices[i]);
  }
  const auto ended = std::chrono::steady_clock::now();
  std::cout << std::chrono::duration<double, std::milli>(ended - started).count()
            << ' ' << checksum << '\n';
}

signed main(signed argc, char** argv) {
  const std::size_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 300000;
  const std::size_t q = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1000000;
  std::mt19937_64 rng(12345);
  std::vector<long long> values(n);
  for (auto& x : values) x = rng() % 1000;
  std::vector<std::size_t> indices(q);
  for (auto& x : indices) x = rng() % n;
  using Vector = Bplustree_Vector<long long, NODE_CAP>;
  using Lazy = Bplustree_LazySegtree<
      SumMonoid, Action<long long, long long, AddSumMapping, AddComposition>,
      true, NODE_CAP>;
  measure<Vector, false>(values, indices, false);
  measure<Vector, false>(values, indices, true);
  measure<Lazy, true>(values, indices, false);
  measure<Lazy, true>(values, indices, true);
}
