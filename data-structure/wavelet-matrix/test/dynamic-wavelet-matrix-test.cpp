#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

#include "data-structure/wavelet-matrix/compressed-dynamic-wavelet-matrix.hpp"
#include "data-structure/wavelet-matrix/dynamic-wavelet-matrix.hpp"

using Values = std::vector<long long>;
constexpr long long lo64 = std::numeric_limits<long long>::min();
constexpr long long hi64 = std::numeric_limits<long long>::max();

template <class WM, class T>
void check_range(const WM& wm, const std::vector<T>& a, long long l, long long r,
                 std::type_identity_t<T> x, std::type_identity_t<T> y, long long k = 0) {
  std::vector<T> sorted(a.begin()+l, a.begin()+r);
  std::sort(sorted.begin(),sorted.end());
  const auto low = std::lower_bound(sorted.begin(), sorted.end(), x);
  const auto up = std::upper_bound(sorted.begin(), sorted.end(), x);
  assert(wm.less(l,r,x) == low-sorted.begin());
  assert(wm.less_equal(l,r,x) == up-sorted.begin());
  assert(wm.greater(l,r,x) == sorted.end()-up);
  assert(wm.greater_equal(l,r,x) == sorted.end()-low);
  assert(wm.count(l,r,x) == up-low);
  const auto high = std::lower_bound(sorted.begin(), sorted.end(), y);
  assert(wm.freq(l,r,x,y) == (x < y ? high-low : 0));
  assert(wm.freq(l,r,y,x) == (y < x ? low-high : 0));
  if (l < r) {
    assert(wm.kth(l,r,k) == sorted[k]);
    assert(wm.kth_largest(l,r,k) == sorted[r-l-1-k]);
    assert(wm.min(l,r) == sorted.front());
    assert(wm.max(l,r) == sorted.back());
  }
}

template <class WM, class T>
void check_values(const WM& wm, const std::vector<T>& a) {
  assert(wm.size() == static_cast<long long>(a.size()));
  assert(wm.empty() == a.empty());
  for (long long i = 0; i < wm.size(); ++i) assert(wm[i] == a[i]);
}

template <class WM>
void check_small(const WM& wm, const Values& a) {
  check_values(wm,a);
  for (long long l = 0; l <= wm.size(); ++l)
    for (long long r = l; r <= wm.size(); ++r) {
      check_range(wm,a,l,r,lo64,hi64);
      check_range(wm,a,l,r,hi64,lo64);
      check_range(wm,a,l,r,0,2);
      if (l < r) check_range(wm,a,l,r,a[l],a[r-1],r-l-1);
    }
}

template <class WM, class CWM>
void domain_tests() {
  WM full;
  assert(full.bit_width() == 64);
  check_small(full,{});
  full.push_back(lo64);
  full.push_back(hi64);
  full.insert(1,0);
  full.insert(2,-1);
  check_small(full,{lo64,0,-1,hi64});
  assert(full.set(0,hi64) == lo64);
  assert(full.set(3,lo64) == hi64);
  check_small(full,{hi64,0,-1,lo64});
  assert(full.pop_back() == lo64);
  full.clear();
  check_small(full,{});
  full.assign({hi64,lo64,hi64});
  check_small(full,{hi64,lo64,hi64});

  for (auto [lo,hi] : {std::pair{lo64,lo64+10},std::pair{hi64-10,hi64},
                       std::pair{-5LL,5LL},std::pair{lo64,0LL}}) {
    WM w({lo,hi,lo},lo,hi);
    assert(w.bit_width() == (lo == lo64 && hi == 0 ? 64 : 4));
    check_small(w,{lo,hi,lo});
    w.insert(1,hi);
    assert(w.set(2,lo) == hi);
    check_small(w,{lo,hi,lo,lo});
    assert(w.erase(0) == lo);
    check_small(w,{hi,lo,lo});
  }

  for (auto x : {lo64,0LL,hi64}) {
    WM w({x,x,x},x,x);
    assert(w.bit_width() == 0);
    w.insert(1,x);
    assert(w.set(0,x) == x);
    assert(w.erase(3) == x);
    check_small(w,{x,x,x});
    w.clear();
    w.push_back(x);
    assert(w.pop_back() == x && w.empty());
    w.assign({x,x});
    check_small(w,{x,x});
  }

  CWM empty;
  assert(!empty.registered(0));
  check_small(empty,{});
  empty.assign({}, {lo64,9,hi64,lo64,9});
  assert(empty.bit_width() == 2 && empty.registered(9) && !empty.registered(0));
  empty.push_back(hi64);
  empty.insert(0,lo64);
  assert(empty.set(1,9) == hi64);
  check_small(empty,{lo64,9});
  empty.clear();
  empty.push_back(hi64);
  check_small(empty,{hi64});
  empty.assign({0,0},{0,0});
  assert(empty.bit_width() == 0);
  check_small(empty,{0,0});

  CWM one({-7,-7});
  assert(one.bit_width() == 0);
  one.insert(1,-7);
  assert(one.set(2,-7) == -7 && one.erase(0) == -7);
  check_small(one,{-7,-7});
  std::cerr << "domain tests passed!\n";
}

template <class WM, class CWM>
void exhaustive_updates() {
  // 4^4 個の初期列で全位置・全更新値を確認する。
  for (long long mask = 0; mask < 256; ++mask) {
    Values a(4);
    for (long long i = 0; i < 4; ++i) a[i] = (mask >> (2*i)) & 3;
    WM w(a,0,3);
    for (long long p = 0; p < 4; ++p)
      for (long long x = 0; x < 4; ++x) {
        const auto old = a[p];
        assert(w.set(p,x) == old);
        a[p] = x;
        check_small(w,a);
        assert(w.set(p,old) == x);
        a[p] = old;
      }
    for (long long p = 0; p <= 4; ++p)
      for (long long x = 0; x < 4; ++x) {
        w.insert(p,x);
        a.insert(a.begin()+p,x);
        check_small(w,a);
        assert(w.erase(p) == x);
        a.erase(a.begin()+p);
      }
    check_values(w,a);
  }
  std::cerr << "exhaustive update tests passed!\n";
}

template <class WM, class RandomValue, class T = long long>
void random_test(WM w, std::vector<T> a, RandomValue random_value, unsigned long long seed) {
  std::mt19937_64 rng(seed);
  check_values(w,a);
  for (long long j = 0; j < 3000; ++j) {
    const long long n = a.size();
    const auto x = random_value(rng);
    const long long p = rng()%(n+1);
    if (n == 0 || rng()%4 == 0) {
      w.insert(p,x);
      a.insert(a.begin()+p,x);
    } else {
      const auto k = static_cast<long long>(rng()%n);
      if (rng()%3 == 0) {
        assert(w.erase(k) == a[k]);
        a.erase(a.begin()+k);
      } else {
        assert(w.set(k,x) == a[k]);
        a[k] = x;
      }
    }
    const long long l = rng()%(a.size()+1), r = rng()%(a.size()+1);
    const auto left = std::min(l,r), right = std::max(l,r);
    const auto kth = left == right ? 0 : static_cast<long long>(rng()%(right-left));
    const auto y = random_value(rng);
    check_range(w,a,left,right,x,y,kth);
    check_range(w,a,left,right,std::numeric_limits<T>::lowest(),std::numeric_limits<T>::max(),kth);
    assert(w.size() == static_cast<long long>(a.size()));
    if (!a.empty()) {
      const auto at = rng()%a.size();
      assert(w[at] == a[at]);
    }
    if (j % 250 == 0) check_values(w,a);
  }
  check_values(w,a);
  WM copy(w);
  WM assigned;
  assigned = copy;
  check_values(assigned,a);
  WM moved(std::move(copy));
  assert(copy.empty());
  check_values(moved,a);
  assigned = std::move(moved);
  check_values(assigned,a);
  assigned.clear();
  assert(assigned.empty());
  assigned.assign(a);
  check_values(assigned,a);
  while (!a.empty()) {
    assert(assigned.pop_back() == a.back());
    a.pop_back();
  }
  assert(assigned.empty());
  std::cerr << "random update tests passed!\n";
}

template <class WM, class CWM>
void packed_build_tests() {
  std::mt19937_64 rng(20261222);
  WM w;
  const Values universe{lo64,-10000,-1,0,1,10000,hi64};
  CWM c({},universe);
  for (long long n : {0LL,1LL,63LL,64LL,65LL,127LL,128LL,129LL,
                       3071LL,3072LL,3073LL,4097LL,6143LL,6144LL,6145LL,257LL,0LL}) {
    Values a(n), small(n);
    for (long long i = 0; i < n; ++i) {
      a[i] = std::bit_cast<long long>(rng());
      small[i] = universe[rng() % universe.size()];
    }
    if (n >= 2) {
      a.front() = lo64;
      a.back() = hi64;
    }
    w.assign(a);
    c.assign(small);
    check_values(w,a);
    check_values(c,small);
    if (n == 0) continue;
    check_range(w,a,0,n,-10000,10000,n/2);
    check_range(c,small,0,n,-1,1,n/2);
    const long long p = n / 2;
    w.insert(p,hi64);
    a.insert(a.begin()+p,hi64);
    c.insert(p,lo64);
    small.insert(small.begin()+p,lo64);
    check_values(w,a);
    check_values(c,small);
    assert(w.erase(p) == hi64);
    assert(c.erase(p) == lo64);
    a.erase(a.begin()+p);
    small.erase(small.begin()+p);
    check_values(w,a);
    check_values(c,small);
  }
  std::cerr << "packed build tests passed!\n";
}

// AVX2で構築時の一時配列が32bit/64bitに切り替わる境界を検査。
template <class WM, class CWM>
void construction_width_tests() {
  std::mt19937_64 rng(20261222);
  for (long long bits : {31LL,32LL,33LL}) {
    const long long span = (1LL << bits)-1;
    for (long long lo : {lo64,-span/2,hi64-span}) {
      const long long hi = lo + span;
      WM w(lo,hi);
      for (long long n : {1LL,63LL,64LL,65LL,127LL,128LL,129LL,3073LL}) {
        Values a(n);
        for (auto& x : a) x = lo + static_cast<long long>(rng() & static_cast<std::uint64_t>(span));
        a.front() = lo;
        a.back() = hi;
        w.assign(a);
        assert(w.bit_width() == bits);
        check_values(w,a);
        check_range(w,a,0,n,lo,hi,n/2);
        const long long p = n/2;
        assert(w.set(p,lo) == a[p]);
        a[p] = lo;
        check_values(w,a);
      }
    }
  }
  std::cerr << "construction width tests passed!\n";
}

template <class WM, class CWM>
void large_layer_tests() {
  std::mt19937_64 rng(999);
  Values a(70000);
  for (auto& x : a) x = rng()%8;
  // 16分岐を超えるLeaf数を持つ層で、構築と更新を確認する。
  WM w(a,0,7);
  for (long long i = 0; i < 1600; ++i) {
    const long long p = rng()%a.size();
    const long long x = rng()%8;
    if (i%3 == 0) {
      w.insert(p,x);
      a.insert(a.begin()+p,x);
    } else if (i%3 == 1) {
      assert(w.erase(p) == a[p]);
      a.erase(a.begin()+p);
    } else {
      assert(w.set(p,x) == a[p]);
      a[p] = x;
    }
    const long long r = std::min<long long>(a.size(),p+200);
    check_range(w,a,p,r,x,8,0);
  }
  check_values(w,a);
  check_range(w,a,0,a.size(),4,5,a.size()/2);
  // 各層のrootが縮退して空になるまで削除し、再び利用する。
  for (long long i = a.size(); i-- > 0;) assert(w.pop_back() == a[i]);
  assert(w.empty());
  w.push_back(6);
  w.push_back(0);
  w.insert(0,7);
  check_small(w,{7,6,0});
  std::cerr << "large layer tests passed!\n";
}

template <class WM, class CWM>
void all_tests() {
  domain_tests<WM,CWM>();
  packed_build_tests<WM,CWM>();
  construction_width_tests<WM,CWM>();
  exhaustive_updates<WM,CWM>();
  auto full = [](auto& rng) { return std::bit_cast<long long>(rng()); };
  auto narrow = [](auto& rng) { return static_cast<long long>(rng()%21)-10; };
  const Values universe{lo64, -1000000000000000000LL, -5, 0, 9, hi64};
  auto compressed = [&](auto& rng) { return universe[rng()%universe.size()]; };
  random_test(WM({lo64,0,hi64}),{lo64,0,hi64},full,489);
  random_test(WM({0,-10,10},-10,10),{0,-10,10},narrow,490);
  random_test(CWM({lo64,0,hi64},universe),
              {lo64,0,hi64},compressed,491);
  large_layer_tests<WM,CWM>();
  std::cerr << "All DynamicWaveletMatrix tests passed!\n";
}

void template_api_tests() {
  DynamicWaveletMatrix empty;
  DynamicWaveletMatrix deduced({lo64,0,hi64});
  DynamicWaveletMatrix bounded({-1,0,1},-1,1);
  DynamicWaveletMatrix<long long, 64> wide({lo64,0,hi64});
  CompressedDynamicWaveletMatrix compressed_empty;
  CompressedDynamicWaveletMatrix compressed({lo64,0,hi64}, {lo64,0,hi64});
  CompressedDynamicWaveletMatrix<long long, 64> compressed_wide({lo64,0,hi64}, {lo64,0,hi64});
  static_assert(std::is_same_v<DynamicWaveletMatrix<>, DynamicWaveletMatrix<long long, 32>>);
  static_assert(std::is_same_v<CompressedDynamicWaveletMatrix<>, CompressedDynamicWaveletMatrix<long long, 32>>);
  static_assert(std::is_same_v<decltype(empty), DynamicWaveletMatrix<long long, 32>>);
  static_assert(std::is_same_v<decltype(deduced), DynamicWaveletMatrix<long long, 32>>);
  static_assert(std::is_same_v<decltype(bounded), DynamicWaveletMatrix<long long, 32>>);
  static_assert(std::is_same_v<decltype(compressed_empty), CompressedDynamicWaveletMatrix<long long, 32>>);
  static_assert(std::is_same_v<decltype(compressed), CompressedDynamicWaveletMatrix<long long, 32>>);
  static_assert(!std::is_same_v<decltype(wide), DynamicWaveletMatrix<>>);
  static_assert(!std::is_same_v<decltype(compressed_wide), CompressedDynamicWaveletMatrix<>>);
  check_small(empty,{});
  check_small(deduced,{lo64,0,hi64});
  check_small(bounded,{-1,0,1});
  check_small(wide,{lo64,0,hi64});
  check_small(compressed_empty,{});
  check_small(compressed,{lo64,0,hi64});
  check_small(compressed_wide,{lo64,0,hi64});
}

// Value と PrefixBits の組み合わせ、型の端点、型の値域外のしきい値を検査する。
template <class Value, long long PrefixBits>
void typed_domain_tests() {
  using WM = DynamicWaveletMatrix<Value, PrefixBits>;
  using CWM = CompressedDynamicWaveletMatrix<Value, PrefixBits>;
  constexpr long long lo = std::numeric_limits<Value>::lowest();
  constexpr long long hi = std::numeric_limits<Value>::max();
  constexpr long long width = std::numeric_limits<Value>::digits + std::numeric_limits<Value>::is_signed;
  const long long middle = lo < 0 ? 0 : hi/2;
  const Values expected{lo, middle, hi, lo, hi};
  const std::vector<Value> a(expected.begin(), expected.end());
  WM empty;
  WM w(a);
  assert(empty.bit_width() == width && w.bit_width() == width);
  check_small(empty,{});
  check_small(w,expected);
  check_range(w,expected,0,w.size(),lo-1,hi+1);
  check_range(w,expected,0,w.size(),hi+1,hi+2);
  w.insert(2,middle);
  Values updated = expected;
  updated.insert(updated.begin()+2,middle);
  assert(w.set(0,hi) == lo);
  updated[0] = hi;
  assert(w.erase(1) == middle);
  updated.erase(updated.begin()+1);
  check_small(w,updated);
  w.assign(a);
  check_small(w,expected);
  WM narrow({middle,middle},middle, middle);
  assert(narrow.bit_width() == 0);
  narrow.push_back(middle);
  check_small(narrow,{middle,middle,middle});
  WM copy(w);
  WM moved(std::move(copy));
  check_small(moved,expected);
  assert(copy.empty() && copy.bit_width() == width);
  copy.push_back(hi);
  check_small(copy,{hi});

  CWM c(a,expected);  // 入力と universe は異なる型でもよい。
  check_small(c,expected);
  check_range(c,expected,0,c.size(),lo-1,hi+1);
  assert(c.set(0,hi) == lo);
  Values ca = expected;
  ca[0] = hi;
  c.push_back(middle);
  ca.push_back(middle);
  check_small(c,ca);
  c.assign(a);
  check_small(c,expected);
  c.assign(std::vector<Value>{static_cast<Value>(middle)},expected);
  check_small(c,{middle});
  CWM all(a);
  check_small(all,expected);
}

void value_template_tests() {
  typed_domain_tests<std::int8_t,32>();
  typed_domain_tests<std::int8_t,64>();
  typed_domain_tests<std::uint8_t,32>();
  typed_domain_tests<std::int16_t,64>();
  typed_domain_tests<std::uint16_t,32>();
  typed_domain_tests<std::int32_t,32>();
  typed_domain_tests<std::int32_t,64>();
  typed_domain_tests<std::uint32_t,32>();
  typed_domain_tests<std::uint32_t,64>();
  // 圧縮した順位が符号付き8bitの最大値を超えても安全。
  Values universe;
  for (long long x = -128; x <= 127; ++x) universe.push_back(x);
  CompressedDynamicWaveletMatrix<std::int8_t> all(universe);
  assert(all.bit_width() == 8);
  check_values(all,universe);
  assert(all.kth(0,256,255) == 127);
  DynamicWaveletMatrix fallback(std::vector<std::int32_t>{-1,0,1});
  static_assert(std::is_same_v<decltype(fallback), DynamicWaveletMatrix<long long,32>>);
  assert(fallback.bit_width() == 64);
  check_small(fallback,{-1,0,1});
  static_assert(dynamic_wavelet_matrix_detail::DomainInteger<std::uint64_t>);
  static_assert(std::is_same_v<DynamicWaveletMatrix<std::int32_t>::value_type,long long>);
  static_assert(std::is_same_v<CompressedDynamicWaveletMatrix<std::uint32_t>::value_type,long long>);
}

// 全域が long long に収まらない整数型について、端点・構築幅・更新を検査する。
template <class T, long long PrefixBits>
void wide_integer_tests() {
  using WM = DynamicWaveletMatrix<T, PrefixBits>;
  using CWM = CompressedDynamicWaveletMatrix<T, PrefixBits>;
  using U = dynamic_wavelet_matrix_detail::UnsignedKey<T>;
  constexpr T lo = std::numeric_limits<T>::lowest(), hi = std::numeric_limits<T>::max();
  constexpr long long width = std::numeric_limits<U>::digits;
  constexpr T pivot = static_cast<T>(U{1} << (width-2));
  static_assert(std::is_same_v<typename WM::value_type,T>);
  static_assert(std::is_same_v<typename CWM::value_type,T>);
  static_assert(std::is_same_v<decltype(std::declval<WM>().kth(0,0,0)),T>);
  static_assert(std::is_same_v<decltype(std::declval<CWM>().erase(0)),T>);
  static_assert(std::is_same_v<decltype(std::declval<WM>().count(0,0,T{})),long long>);
  static_assert(std::is_same_v<decltype(std::declval<CWM>().size()),long long>);

  const std::vector<T> a{hi,lo,pivot,T{0},lo,hi,pivot+1};
  auto check_all = [&](const auto& w, const std::vector<T>& expected) {
    check_values(w,expected);
    for (long long l = 0; l <= w.size(); ++l)
      for (long long r = l; r <= w.size(); ++r) {
        check_range(w,expected,l,r,lo,hi);
        check_range(w,expected,l,r,hi,lo);
        check_range(w,expected,l,r,pivot,pivot+1,l == r ? 0 : r-l-1);
      }
  };
  WM w(a);
  CWM c(a);
  assert(w.bit_width() == width && c.bit_width() == (std::numeric_limits<T>::is_signed ? 3 : 2));
  check_all(w,a);
  check_all(c,a);
  auto exercise = [&](auto& matrix) {
    auto expected = a;
    matrix.insert(1,hi);
    expected.insert(expected.begin()+1,hi);
    assert(matrix.set(0,lo) == hi);
    expected[0] = lo;
    assert(matrix.erase(2) == lo);
    expected.erase(expected.begin()+2);
    check_all(matrix,expected);
    matrix.clear();
    check_all(matrix,{});
    matrix.assign(a);
    check_all(matrix,a);
    assert(matrix.pop_back() == a.back());
    matrix.push_back(a.back());
    check_all(matrix,a);
  };
  exercise(w);
  exercise(c);

  // 型の端点で0層、32/64bitを超える幅の境界、64bitパック末尾、複数Leafを網羅する。
  std::mt19937_64 rng(128489 + PrefixBits);
  auto random_key = [](auto& engine) -> U {
    if constexpr (sizeof(U) > 8)
      return (U(engine()) << 64) | U(engine());
    else
      return U(engine());
  };
  for (long long bits : {0LL,1LL,31LL,32LL,33LL,63LL,64LL,65LL,127LL,128LL}) {
    if (bits > width) continue;
    const U span = bits == width ? std::numeric_limits<U>::max() : (U{1} << bits)-1;
    for (T base : {lo, std::bit_cast<T>(static_cast<U>(hi)-span)}) {
      const T upper = std::bit_cast<T>(static_cast<U>(base)+span);
      WM bounded(base,upper);
      assert(bounded.bit_width() == bits);
      for (long long n : {1LL,63LL,64LL,65LL,129LL,3073LL}) {
        std::vector<T> input(n);
        for (auto& x : input)
          x = std::bit_cast<T>(static_cast<U>(base)+(random_key(rng)&span));
        input.front() = base;
        input.back() = upper;
        bounded.assign(input);
        check_values(bounded,input);
        check_range(bounded,input,0,n,base,upper,n/2);
        if (base != lo) check_range(bounded,input,0,n,base-1,base,n/2);
        if (upper != hi) check_range(bounded,input,0,n,upper+1,hi,n/2);
        assert(bounded.set(n/2,upper) == input[n/2]);
        input[n/2] = upper;
        bounded.insert(n/2,base);
        input.insert(input.begin()+n/2,base);
        assert(bounded.erase(n/2) == base);
        input.erase(input.begin()+n/2);
        check_values(bounded,input);
      }
    }
  }
  auto full = [&](auto& engine) { return std::bit_cast<T>(random_key(engine)); };
  random_test(WM(a),a,full,489128);
  auto registered = [&](auto& engine) { return a[engine()%a.size()]; };
  random_test(CWM(a),a,registered,490128);

  // 異なる幅・符号のvector、初期化リスト、登録表の再構築。
  WM mixed(std::vector<long long>{0,1});
  assert(mixed[1] == T{1});
  mixed.assign({lo,hi});
  assert(mixed[0] == lo && mixed[1] == hi);
  CWM compressed(std::vector<long long>{0}, std::vector<T>{lo,0,1,hi});
  compressed.insert(1,hi);
  assert(compressed.set(0,lo) == T{0});
  compressed.assign({hi,lo},{lo,hi});
  assert(compressed.bit_width() == 1 && compressed[0] == hi && compressed[1] == lo);
  compressed.assign({hi},{hi});
  assert(compressed.bit_width() == 0 && compressed[0] == hi);
  assert(!compressed.registered(lo));
  std::cerr << "wide integer tests passed!\n";
}

void wide_value_template_tests() {
  using dynamic_wavelet_matrix_detail::integer_less;
  wide_integer_tests<std::uint64_t,32>();
  wide_integer_tests<std::uint64_t,64>();
  static_assert(integer_less(-1LL,std::uint64_t{0}));
  static_assert(!integer_less(std::uint64_t{0},-1LL));
#if defined(__SIZEOF_INT128__)
  wide_integer_tests<__int128_t,32>();
  wide_integer_tests<__int128_t,64>();
  wide_integer_tests<__uint128_t,32>();
  wide_integer_tests<__uint128_t,64>();
  static_assert(integer_less(std::numeric_limits<__int128_t>::max(),
                            std::numeric_limits<__uint128_t>::max()));
  static_assert(!integer_less(std::numeric_limits<__uint128_t>::max(),
                             std::numeric_limits<__int128_t>::max()));
  static_assert(integer_less(std::numeric_limits<__int128_t>::min(),0ULL));
  static_assert(!integer_less(0ULL,std::numeric_limits<__int128_t>::min()));
  // 入力の型が主型より広くても、実際の値が範囲内なら構築可能。
  DynamicWaveletMatrix<std::int32_t> small(std::vector<__uint128_t>{0,1,2});
  CompressedDynamicWaveletMatrix<std::int32_t> compressed(std::vector<__int128_t>{-1,0,1});
  check_small(small,{0,1,2});
  check_small(compressed,{-1,0,1});
#endif
}

signed main() {
  template_api_tests();
  value_template_tests();
  wide_value_template_tests();
  all_tests<DynamicWaveletMatrix<long long, 64>, CompressedDynamicWaveletMatrix<long long, 64>>();
  all_tests<DynamicWaveletMatrix<>, CompressedDynamicWaveletMatrix<>>();
}
