// 独立した vector による大規模ストレステスト。通常の test/ とは分離する。
// g++ -std=c++23 -O2 -I. data-structure/bit-vector/verify/dynamic-bit-vector-stress.cpp
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

signed main() {
  std::mt19937_64 rng(20261222);
  std::vector<std::uint8_t> a(100000);
  for (auto& x : a) x = rng() % 2;
  DynamicBitVector b(a);
  auto rank = [&](long long p) {
    return static_cast<long long>(std::count(a.begin(),a.begin()+p,1));
  };
  auto check = [&] {
    assert(b.size() == static_cast<long long>(a.size()));
    long long ones = 0;
    for (long long p = 0; p < b.size(); ++p) {
      assert(b[p] == static_cast<bool>(a[p]));
      assert(b.rank1(p) == ones);
      if (a[p]) assert(b.select1(ones++) == p);
      else assert(b.select0(p-ones) == p);
    }
    assert(b.count1() == ones);
  };
  // ランダムな位置を更新して各階層の分割・再分配・結合を起こす。
  for (long long phase = 0; phase < 3; ++phase) {
    for (long long j = 0; j < 100000; ++j) {
      const long long n = a.size();
      const long long p = rng() % (n+1);
      const bool x = rng() % 2;
      assert(b.rank1(p) == rank(p));
      if (phase == 0 || (phase == 1 && rng()%4 == 0)) {
        assert(b.insert_rank(p,x) == rank(p));
        a.insert(a.begin()+p,x);
      } else if (phase == 1) {
        const long long k = std::min(p,n-1);
        assert((b.erase_rank(k) == std::pair{static_cast<bool>(a[k]),rank(k)}));
        a.erase(a.begin()+k);
      } else {
        const long long k = std::min(p,n-1);
        assert((b.set_rank(k,x) == std::pair{static_cast<bool>(a[k]),rank(k)}));
        a[k] = x;
      }
      if (j % 10000 == 0) check();
    }
    check();
  }
  // 移動・rank融合。局所移動と離れたLeaf間の移動を交互に行う。
  for (long long j = 0; j < 50000; ++j) {
    const long long from = rng()%a.size();
    const long long to = j%2 ? rng()%a.size() :
        std::clamp(from + static_cast<long long>(rng()%8193) - 4096,0LL,
                   static_cast<long long>(a.size())-1);
    const bool value = rng()%2, old = a[from];
    const auto old_rank = rank(from);
    a.erase(a.begin()+from);
    const auto new_rank = rank(to);
    a.insert(a.begin()+to,value);
    const auto result = b.move_rank(from,to,value);
    assert(result.previous == old && result.old_rank == old_rank && result.new_rank == new_rank);
    if (j%5000 == 0) check();
  }
  check();
  // ランダムな順序で空にし、解放した ID を再利用する。
  while (!a.empty()) {
    const long long p = rng()%a.size();
    assert(b.erase(p) == static_cast<bool>(a[p]));
    a.erase(a.begin()+p);
    if (a.size()%10000 == 0) check();
  }
  assert(b.empty());
  b.assign(std::vector<bool>(100000,true));
  assert(b.rank1(100000)==100000 && b.select0(0)==100000);
  std::cerr << "DynamicBitVector stress tests passed!\n";
}
