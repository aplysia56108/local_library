#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

using Bits = std::vector<std::uint8_t>;
using Rank = std::pair<bool, long long>;

template <class BV>
void check_all(const BV& b, const Bits& a) {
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

template <class BV>
void boundary_tests() {
  for (long long n : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,1024LL,
                       2048LL,3072LL,3073LL,4095LL,4096LL,4097LL,6144LL,6145LL}) {
    for (long long pattern : {0LL,1LL,2LL}) {
      Bits a(n);
      for (long long i = 0; i < n; ++i)
        a[i] = pattern == 2 ? (i % 3 != 0) : pattern;
      BV b(a);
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
  BV b(std::vector<bool>{true,false,true});
  check_all(b, Bits{1,0,1});
  b.assign(std::vector<long long>{0,0,1});
  check_all(b, Bits{0,0,1});
  BV copy(b);
  b.clear();
  check_all(copy, Bits{0,0,1});
  BV moved(std::move(copy));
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

// 挿入直後・削除直後の全 prefix を検査する。逆操作で誤りが相殺されないようにする。
template <class BV>
void prefix_delta_tests() {
  for (long long n : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,
                       511LL,512LL,513LL,1023LL,1024LL,1025LL,
                       2047LL,2048LL,2049LL,3071LL,3072LL,4095LL,4096LL}) {
    for (long long pattern : {0LL,1LL,2LL,3LL}) {
      Bits a(n);
      for (long long i = 0; i < n; ++i)
        a[i] = pattern == 0 ? 0 : pattern == 1 ? 1 :
               pattern == 2 ? i % 2 : i % 7 != 0;
      // 3072bit まで bulk build し、4096bit まで単一 Leaf を成長させる。
      const long long initial = std::min(n,3072LL);
      BV original(Bits(a.begin(),a.begin()+initial));
      for (long long i = initial; i < n; ++i) original.push_back(a[i]);
      for (long long p : {0LL,63LL,64LL,255LL,256LL,511LL,512LL,
                          1023LL,1024LL,2047LL,2048LL,3071LL,3072LL,n-1,n}) {
        if (p < 0 || p > n) continue;
        for (bool value : {false,true}) {
          auto b = original;
          auto expected = a;
          assert(b.insert_rank(p,value) == prefix(expected,p));
          expected.insert(expected.begin()+p,value);
          check_all(b,expected);
          // 別の位置を削除するケースも試す（末尾 group の消滅を含む）。
          const long long k = value ? p : n;
          assert((b.erase_rank(k) == Rank{static_cast<bool>(expected[k]),prefix(expected,k)}));
          expected.erase(expected.begin()+k);
          check_all(b,expected);
          // 元の長さから直接削除し、group/word が減る場合も検査。
          if (p < n) {
            b = original;
            expected = a;
            assert((b.erase_rank(p) == Rank{static_cast<bool>(expected[p]),prefix(expected,p)}));
            expected.erase(expected.begin()+p);
            check_all(b,expected);
          }
        }
      }
    }
  }
  std::cerr << "prefix delta tests passed!\n";
}

template <class BV>
void packed_build_tests() {
  std::mt19937_64 rng(20261222);
  BV b;
  auto test = [&](long long n, long long pattern) {
    Bits a(n);
    // 末尾の未使用 bit は意図的に1のままにする。
    std::vector<std::uint64_t> packed((n + 63) / 64, ~std::uint64_t{0});
    for (long long i = 0; i < n; ++i) {
      a[i] = pattern == 0 ? 0 : pattern == 1 ? 1 :
             pattern == 2 ? i % 3 == 0 : rng() % 2;
      if (!a[i]) packed[i / 64] &= ~(std::uint64_t{1} << (i % 64));
    }
    b.assign_packed(packed,n);
    check_all(b,a);
    // 構築後の挿入・削除・更新でもパディングが混入しない。
    const long long p = n / 2;
    assert(b.insert_rank(p,true) == prefix(a,p));
    a.insert(a.begin()+p,1);
    check_all(b,a);
    assert((b.set_rank(p,false) == Rank{true,prefix(a,p)}));
    a[p] = 0;
    assert((b.erase_rank(p) == Rank{false,prefix(a,p)}));
    a.erase(a.begin()+p);
    check_all(b,a);
    // 通常の assign と交互に使用しても再構築できる。
    b.assign(a);
    check_all(b,a);
  };
  for (long long n : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,
                       3071LL,3072LL,3073LL,4095LL,4096LL,4097LL,
                       6143LL,6144LL,6145LL,70001LL})
    for (long long pattern = 0; pattern < 4; ++pattern) test(n,pattern);
  // 2個目の Leaf の開始位置を全64種類の word 内オフセットにする。
  for (long long n = 3073; n <= 3200; ++n) test(n,3);
  b.assign_packed({},0);
  check_all(b,{});
  std::cerr << "packed build tests passed!\n";
}

// AVX2対象の整数型と、その対象外の型で同じビット列が得られることを検証。
template <class BV, class Bit>
void typed_build_tests(const Bits& a) {
  BV b;
  const std::vector<Bit> v(a.begin(),a.end());
  b.assign(v);
  check_all(b,a);
}

template <class BV>
void typed_packing_tests() {
  std::mt19937_64 rng(20261222);
  for (long long n : {0LL,1LL,31LL,32LL,63LL,64LL,65LL,127LL,128LL,129LL,
                       255LL,256LL,257LL,3071LL,3072LL,3073LL,3137LL,4097LL,6145LL}) {
    for (long long pattern : {0LL,1LL,2LL}) {
      Bits a(n);
      for (auto& bit : a) bit = pattern == 2 ? rng()%2 : pattern;
      typed_build_tests<BV, std::uint8_t>(a);
      typed_build_tests<BV, std::int8_t>(a);
      typed_build_tests<BV, std::uint32_t>(a);
      typed_build_tests<BV, std::int32_t>(a);
      typed_build_tests<BV, std::uint64_t>(a);
      typed_build_tests<BV, long long>(a);
      typed_build_tests<BV, std::uint16_t>(a);
      typed_build_tests<BV, bool>(a);
    }
  }
  std::cerr << "typed packing tests passed!\n";
}

template <class BV>
void check_move(BV& b, Bits& a, long long from, long long to, bool value) {
  const bool old = a[from];
  const auto old_rank = prefix(a,from);
  a.erase(a.begin()+from);
  const auto new_rank = prefix(a,to);
  a.insert(a.begin()+to,value);
  const auto result = b.move_rank(from,to,value);
  assert(result.previous == old && result.old_rank == old_rank && result.new_rank == new_rank);
  assert(b.size() == static_cast<long long>(a.size()));
  assert(b[to] == value);
}

template <class BV>
void move_rank_tests() {
  // 小規模の全ビットパターン・全位置・両方の挿入値。
  for (long long n = 1; n <= 8; ++n)
    for (long long pattern = 0; pattern < (1LL << n); ++pattern) {
      Bits a(n);
      for (long long i = 0; i < n; ++i) a[i] = (pattern >> i) & 1;
      BV original(a);
      for (long long from = 0; from < n; ++from)
        for (long long to = 0; to < n; ++to)
          for (bool value : {false,true}) {
            auto b = original;
            auto expected = a;
            check_move(b,expected,from,to,value);
            check_all(b,expected);
          }
    }

  // word/group/Leaf境界、均等分割で非word境界に揃うLeaf、部分word、満杯の単一Leaf。
  for (long long n : {63LL,64LL,65LL,255LL,256LL,257LL,3072LL,3073LL,4096LL,6145LL}) {
    Bits a(n);
    for (long long i = 0; i < n; ++i) a[i] = i % 3 != 0;
    const long long initial = n == 4096 ? 3072 : n;
    BV original(Bits(a.begin(),a.begin()+initial));
    for (long long i = initial; i < n; ++i) original.push_back(a[i]);
    std::vector<long long> positions;
    for (long long p : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,
                        1023LL,1024LL,n/2-1,n/2,n/2+1,n-1})
      if (0 <= p && p < n) positions.push_back(p);
    for (long long from : positions)
      for (long long to : positions)
        for (bool value : {false,true}) {
          auto b = original;
          auto expected = a;
          check_move(b,expected,from,to,value);
          check_all(b,expected);
        }
  }

  // source Leaf が1024bit（削除でunderflow）、destination Leaf が4096bit（挿入でsplit）。
  for (bool full_dest : {false,true}) {
    Bits a(6144);
    for (long long i = 0; i < static_cast<long long>(a.size()); ++i) a[i] = i % 5 != 0;
    BV b(a);
    if (full_dest) {
      for (long long i = 0; i < 1024; ++i) {
        b.push_back(i%2);
        a.push_back(i%2);
      }
    } else {
      for (long long i = 0; i < 2048; ++i) {
        assert(b.erase(0) == static_cast<bool>(a.front()));
        a.erase(a.begin());
      }
    }
    check_move(b,a,0,a.size()-1,true);
    check_all(b,a);
    check_move(b,a,a.size()-1,0,false);
    check_all(b,a);
  }

  // 複数段の Internal を跨ぎ、同一leaf近辺への移動も混ぜる。
  std::mt19937_64 rng(20261223);
  Bits a(100000);
  for (auto& x : a) x = rng()%2;
  BV b(a);
  for (long long i = 0; i < 4000; ++i) {
    const long long from = rng()%a.size();
    const long long to = i%2 ? rng()%a.size() :
        std::clamp(from + static_cast<long long>(rng()%513) - 256,0LL,
                   static_cast<long long>(a.size())-1);
    check_move(b,a,from,to,rng()%2);
    if (i%400 == 0) check_all(b,a);
  }
  check_all(b,a);
  std::cerr << "move rank tests passed!\n";
}

template <class BV>
void random_tests() {
  std::mt19937_64 rng(489);
  Bits a(6100);
  for (auto& x : a) x = rng() % 2;
  BV b(a);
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

// 2点のrankを共通のLeafで求める場合のword/group境界・末尾を検査する。
template <class BV>
void leaf_rank_pair_tests() {
  std::mt19937_64 rng(489);
  for (long long n : {0LL,1LL,63LL,64LL,65LL,255LL,256LL,257LL,
                       511LL,512LL,513LL,3072LL,3073LL,4095LL,4096LL,4097LL,8193LL}) {
    for (long long pattern : {0LL,1LL,2LL,3LL}) {
      Bits a(n);
      for (long long i = 0; i < n; ++i)
        a[i] = pattern == 0 ? 0 : pattern == 1 ? 1 :
               pattern == 2 ? (i/64)%2 : rng()%2;
      // 3072bitから成長させ、4096bitまで単一のLeafを利用する。
      const long long initial = std::min(n,3072LL);
      BV b(Bits(a.begin(),a.begin()+initial));
      for (long long i = initial; i < n; ++i) b.push_back(a[i]);
      auto check = [&] {
        const long long size = a.size();
        std::vector<long long> pref(size+1);
        for (long long i = 0; i < size; ++i) pref[i+1] = pref[i]+a[i];
        auto pair = [&](long long l, long long r) {
          assert((b.rank1_pair(l,r) == std::pair{pref[l],pref[r]}));
        };
        for (long long l = 0; l <= size; ++l) {
          if (size <= 257) {
            for (long long r = l; r <= size; ++r) pair(l,r);
          } else {
            for (long long d : {0LL,1LL,2LL,63LL,64LL,65LL,127LL,128LL,
                                 191LL,192LL,255LL,256LL,257LL})
              pair(l,std::min(size,l+d));
            for (long long r : {l/64*64+64,l/256*256+256,size})
              pair(l,std::min(size,r));
          }
        }
      };
      check();
      // 非均一なビット列に対する更新後の累積和も検査する。
      if (n >= 2 && pattern >= 2) {
        const long long pos = n/2;
        b.set(pos,!a[pos]);
        a[pos] ^= 1;
        b.insert(pos,true);
        a.insert(a.begin()+pos,1);
        check();
        b.erase(pos-1);
        a.erase(a.begin()+pos-1);
        check();
      }
    }
  }
  std::cerr << "leaf rank pair tests passed!\n";
}

// すべての root の子数と、複数階層における子の境界を検査する。
template <class BV>
void child_search_tests() {
  constexpr long long block = 3072;
  for (long long blocks = 2; blocks <= 33; ++blocks) {
    Bits a(blocks * block);
    for (long long pattern : {0LL, 1LL}) {
      // 全0/全1のLeafを連続させ、select用のprefixの同値を作る。
      for (long long i = 0; i < static_cast<long long>(a.size()); ++i)
        a[i] = ((i / block) % 3 == 0) ^ pattern;
      BV b(a);
      std::vector<long long> pref(a.size() + 1), positions[2];
      for (long long i = 0; i < static_cast<long long>(a.size()); ++i) {
        pref[i+1] = pref[i] + a[i];
        positions[a[i]].push_back(i);
      }
      const long long n = a.size();
      for (long long j = 0; j <= blocks; ++j) {
        for (long long d : {-1LL, 0LL, 1LL}) {
          const long long p = j * block + d;
          if (p < 0 || p > n) continue;
          assert(b.rank1(p) == pref[p]);
          const long long r = std::min(n, p + block);
          assert((b.rank1_pair(p,r) == std::pair{pref[p],pref[r]}));
          if (p < n) assert((b.access_rank(p) == Rank{static_cast<bool>(a[p]),pref[p]}));
          for (long long bit : {0LL, 1LL}) {
            const long long k = bit ? pref[p] : p - pref[p];
            for (long long t : {k-1,k,k+1}) {
              if (t < 0) continue;
              const long long expected = t < static_cast<long long>(positions[bit].size())
                  ? positions[bit][t] : n;
              assert(b.select(t,bit) == expected);
            }
          }
          // 境界および末尾への挿入後も探索先が正しいこと。
          assert(b.insert_rank(p,true) == pref[p]);
          assert((b.access_rank(p) == Rank{true,pref[p]}));
          assert((b.erase_rank(p) == Rank{true,pref[p]}));
          assert(b.rank1(p) == pref[p]);
        }
      }
    }
  }
  std::cerr << "child search tests passed!\n";
}

template <class BV>
void rebalance_tests() {
  // 兄弟の合計が4096を超える削除で、非word境界の再分配を生じさせる。
  Bits a(6144);
  for (long long i = 0; i < static_cast<long long>(a.size()); ++i) a[i] = i % 5 == 0;
  BV b(a);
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

template <class BV>
void all_tests() {
  boundary_tests<BV>();
  prefix_delta_tests<BV>();
  packed_build_tests<BV>();
  typed_packing_tests<BV>();
  move_rank_tests<BV>();
  random_tests<BV>();
  leaf_rank_pair_tests<BV>();
  child_search_tests<BV>();
  rebalance_tests<BV>();
  std::cerr << "All DynamicBitVector tests passed!\n";
}

void capacity_tests() {
  DynamicBitVector<32> b(std::vector<long long>{0,1,1});
  bool rejected = false;
  try {
    b.assign_packed({}, static_cast<long long>(std::numeric_limits<std::uint32_t>::max()) + 1);
  } catch (const std::length_error&) {
    rejected = true;
  }
  assert(rejected);
  check_all(b, {0,1,1});
}

void template_api_tests() {
  DynamicBitVector empty;
  DynamicBitVector deduced(std::vector<long long>{0,1,1});
  DynamicBitVector<64> wide(std::vector<long long>{0,1,1});
  static_assert(std::is_same_v<DynamicBitVector<>, DynamicBitVector<32>>);
  static_assert(std::is_same_v<decltype(empty), DynamicBitVector<32>>);
  static_assert(std::is_same_v<decltype(deduced), DynamicBitVector<32>>);
  static_assert(!std::is_same_v<decltype(wide), DynamicBitVector<>>);
  check_all(empty, {});
  check_all(deduced, {0,1,1});
  check_all(wide, {0,1,1});
}

signed main() {
  template_api_tests();
  all_tests<DynamicBitVector<64>>();
  all_tests<DynamicBitVector<>>();
  capacity_tests();
}
