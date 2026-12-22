#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

using Bits = std::vector<std::uint8_t>;
using Rank = std::pair<bool, long long>;

void check_all(const DynamicBitVector& b, const Bits& a) {
  const long long n = a.size();
  assert(b.size() == n && b.empty() == a.empty());
  long long one = 0, zero = 0;
  for (long long i = 0; i < n; ++i) {
    assert(b.rank1(i) == one);
    assert(b.rank0(i) == zero);
    assert(b.rank(i, false) == zero && b.rank(i, true) == one);
    assert(b[i] == static_cast<bool>(a[i]));
    assert((b.access_rank(i) == Rank{static_cast<bool>(a[i]), one}));
    if (a[i]) assert(b.select1(one++) == i);
    else assert(b.select0(zero++) == i);
  }
  assert(b.rank1(n) == one && b.rank0(n) == zero);
  assert(b.count1() == one && b.count0() == zero);
  assert(b.select(one, true) == n && b.select(zero, false) == n);
  assert(b.select(n+10, true) == n && b.select(n+10, false) == n);
  assert((b.rank1_pair(0,n) == std::pair{0LL,one}));
  assert((b.rank1_pair(n,n) == std::pair{one,one}));
}

long long prefix(const Bits& a, long long p) {
  return std::accumulate(a.begin(), a.begin() + p, 0LL);
}

void boundary_tests() {
  for (long long n : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,1024LL,
                       2048LL,3072LL,3073LL,4095LL,4096LL,4097LL,6144LL,6145LL}) {
    for (long long pattern : {0LL,1LL,2LL}) {
      Bits a(n);
      for (long long i = 0; i < n; ++i)
        a[i] = pattern == 2 ? (i % 3 != 0) : pattern;
      DynamicBitVector b(a);
      check_all(b, a);
      for (long long p : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,2047LL,2048LL,4095LL,4096LL,n}) {
        if (p > n) continue;
        const bool bit = p % 2 == 0;
        assert(b.insert_rank(p, bit) == prefix(a, p));
        a.insert(a.begin()+p, bit);
        assert(b[p] == bit);
        const auto rank = prefix(a, p);
        assert((b.set_rank(p, !bit) == Rank{bit,rank}));
        a[p] = !bit;
        assert((b.erase_rank(p) == Rank{!bit,rank}));
        a.erase(a.begin()+p);
      }
      check_all(b,a);
    }
  }
  // vector<bool> は proxy reference でも構築可能。
  DynamicBitVector b(std::vector<bool>{true,false,true});
  check_all(b, Bits{1,0,1});
  b.assign(std::vector<long long>{0,0,1});
  check_all(b, Bits{0,0,1});
  DynamicBitVector copy(b);
  b.clear();
  check_all(copy, Bits{0,0,1});
  DynamicBitVector moved(std::move(copy));
  assert(copy.empty());
  check_all(moved, Bits{0,0,1});
  b = std::move(moved);
  check_all(b, Bits{0,0,1});
  assert(b.set(1, true) == false);
  assert(b.pop_back() == true);
  b.push_back(false);
  check_all(b, Bits{0,1,0});
  std::cerr << "boundary tests passed!\n";
}

void random_tests() {
  std::mt19937_64 rng(489);
  Bits a(6100);
  for (auto& x : a) x = rng() % 2;
  DynamicBitVector b(a);
  for (long long t = 0; t < 12000; ++t) {
    const long long n = a.size();
    const long long p = rng() % (n+1);
    const bool bit = rng() & 1;
    const long long r = prefix(a,p);
    switch (rng() % 4) {
      case 0:
        assert(b.insert_rank(p,bit) == r);
        a.insert(a.begin()+p,bit);
        break;
      case 1:
        if (p < n) {
          assert((b.erase_rank(p) == Rank{static_cast<bool>(a[p]),r}));
          a.erase(a.begin()+p);
        }
        break;
      case 2:
        if (p < n) {
          assert((b.set_rank(p,bit) == Rank{static_cast<bool>(a[p]),r}));
          a[p] = bit;
        }
        break;
      default:
        if (p < n) assert((b.access_rank(p) == Rank{static_cast<bool>(a[p]),r}));
        break;
    }
    const auto l = static_cast<long long>(rng() % (a.size()+1));
    const auto h = static_cast<long long>(rng() % (a.size()+1));
    const auto lo = std::min(l,h), hi = std::max(l,h);
    assert((b.rank1_pair(lo,hi) == std::pair{prefix(a,lo),prefix(a,hi)}));
    assert(b.size() == static_cast<long long>(a.size()));
    if (t % 1000 == 0) check_all(b,a);
  }
  check_all(b,a);
  std::cerr << "random tests passed!\n";
}

void rebalance_tests() {
  // 兄弟の合計が4096を超える削除で、非word境界の再分配を生じさせる。
  Bits a(6144);
  for (long long i = 0; i < static_cast<long long>(a.size()); ++i) a[i] = i % 5 == 0;
  DynamicBitVector b(a);
  for (long long i = 0; i < 1000; ++i) {
    b.push_back(i % 2);
    a.push_back(i % 2);
  }
  for (long long i = 0; i < 2300; ++i) {
    assert(b.erase(1) == static_cast<bool>(a[1]));
    a.erase(a.begin()+1);
  }
  check_all(b,a);
  // Leaf 結合と内部ノードの split / merge、root の縮退、Pool 再利用。
  b.clear();
  constexpr long long n = 80000;
  for (long long repeat = 0; repeat < 2; ++repeat) {
    for (long long i = 0; i < n; ++i) b.push_back(i % 3 == 0);
    assert(b.size() == n && b.count1() == (n+2)/3);
    for (long long i = 0; i < n/2; ++i) {
      assert(b.erase_rank(0) == (Rank{i%3==0,0}));
      assert(b.pop_back() == ((n-1-i)%3==0));
      if (i % 700 == 0) {
        const long long lo = i+1, hi = n-i-1;
        const auto expected = (hi+2)/3 - (lo+2)/3;
        assert(b.count1() == expected);
        assert(b.size() == hi-lo);
      }
    }
    assert(b.empty() && b.count1() == 0 && b.select0(0) == 0);
  }
  std::cerr << "rebalance tests passed!\n";
}

signed main() {
  boundary_tests();
  random_tests();
  rebalance_tests();
  std::cerr << "All DynamicBitVector tests passed!\n";
}
