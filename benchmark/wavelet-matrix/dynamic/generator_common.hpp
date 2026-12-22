#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>
#include <fstream>
#include <limits>
#include <random>
#include <vector>

namespace dynamic_wavelet_bench {

enum class Op { build, query, insert, erase, set, mixed };
struct Query { long long t, l, r, x, y; };

// N / Q のテンプレート引数変更で、小さいフィクスチャによる動作確認も可能。
// 正解は独立した vector と nth_element / count_if で生成する。
template <bool Wide, Op op, long long N = 100000, long long Q = 100000>
signed generate() {
  static_assert(N > 0 && Q >= 0);
  constexpr long long n = op == Op::erase ? N+Q : N;
  constexpr long long q = op == Op::build ? 0 : Q;
  constexpr auto lo = Wide ? std::numeric_limits<long long>::min() : -100000LL;
  constexpr auto hi = Wide ? std::numeric_limits<long long>::max() : 100000LL;
  std::mt19937_64 rng(489);
  auto key = [&]() -> long long {
    if constexpr (Wide) return std::bit_cast<long long>(rng());
    else return static_cast<long long>(rng()%200001)-100000;
  };
  std::vector<long long> initial(n);
  for (auto& x : initial) x = key();
  initial.front() = lo;
  if (n > 1) initial.back() = hi;
  auto a = initial, universe = initial;
  std::vector<Query> queries;
  queries.reserve(q);
  std::ofstream out("out.txt");
  for (long long i = 0; i < q; ++i) {
    long long t = rng()%4;
    if constexpr (op == Op::insert) t = 4;
    if constexpr (op == Op::erase) t = 5;
    if constexpr (op == Op::set) t = 6;
    if constexpr (op == Op::mixed) {
      const auto p = rng()%10;
      t = p<2 ? 4 : p<4 ? 5 : p<6 ? 6 : p-6;
    }
    const long long size = a.size();
    if (size == 0) t = 4;
    Query query{t,0,0,0,0};
    auto& [type,l,r,x,y] = query;
    if (type == 4) {
      l = rng()%(size+1);
      x = key();
      universe.push_back(x);
      a.insert(a.begin()+l,x);
      out << 0 << '\n';
    } else if (type == 5) {
      l = rng()%size;
      out << a[l] << '\n';
      a.erase(a.begin()+l);
    } else if (type == 6) {
      l = rng()%size;
      x = i%8 == 0 ? a[l] : key();
      universe.push_back(x);
      out << a[l] << '\n';
      a[l] = x;
    } else if (type == 0) {
      l = rng()%size;
      out << a[l] << '\n';
    } else {
      l = rng()%size;
      if (i%32 == 0) {
        r = rng()%size;
        if (l > r) std::swap(l,r);
        ++r;
      } else r = std::min(size,l+1+static_cast<long long>(rng()%512));
      if (type == 1) {
        x = rng()%(r-l);
        std::vector<long long> tmp(a.begin()+l,a.begin()+r);
        std::nth_element(tmp.begin(),tmp.begin()+x,tmp.end());
        out << tmp[x] << '\n';
      } else if (type == 2) {
        x = key();
        y = key();
        if (x > y) std::swap(x,y);
        if (i%41 == 0) r = l;
        if (i%17 == 0) x = y;
        if (i%16 == 0) x = lo;
        if (i%16 == 1) y = hi;
        out << std::count_if(a.begin()+l,a.begin()+r,[&](long long v) {
          return x <= v && v < y;
        }) << '\n';
      } else {
        x = i%2 ? a[rng()%size] : key();
        if (i%41 == 0) r = l;
        out << std::count(a.begin()+l,a.begin()+r,x) << '\n';
      }
    }
    queries.push_back(query);
  }
  for (auto x : a) out << x << '\n';

  std::ofstream in("in.txt");
  in << n << ' ' << q << ' ' << universe.size() << '\n';
  for (auto x : initial) in << x << '\n';
  for (auto x : universe) in << x << '\n';
  for (const auto& [t,l,r,x,y] : queries)
    in << t << ' ' << l << ' ' << r << ' ' << x << ' ' << y << '\n';
  return in && out ? 0 : 1;
}

}  // namespace dynamic_wavelet_bench
