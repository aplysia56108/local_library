#pragma once

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <numeric>
#include <random>
#include <vector>

namespace bit_vector_bench {

enum class Op { build, rank, rank_pair, access_rank, select, insert, erase, set, mixed };
enum class RankPairRange { mixed, local, random };

// 独立した std::vector の参照実装。
// 読み取り専用では累積和・1の位置配列、更新時は逐次計算により期待値を生成する。
template <Op op, long long Density = 50, RankPairRange PairRange = RankPairRange::mixed>
signed generate() {
  constexpr long long n = op == Op::erase ? 200000 : 100000;
  constexpr long long q = op == Op::build ? 0 : 100000;
  constexpr bool read_only = op == Op::build || op == Op::rank ||
      op == Op::rank_pair || op == Op::access_rank || op == Op::select;
  std::mt19937_64 rng(489);
  auto bit = [&]() -> bool { return rng() % 100 < Density; };
  std::vector<std::uint8_t> a(n);
  std::ofstream in("in.txt"), out("out.txt");
  in << n << ' ' << q << '\n';
  long long ones = 0;
  for (auto& x : a) {
    x = bit();
    in << static_cast<long long>(x) << '\n';
    ones += x;
  }
  std::vector<long long> pref, positions;
  if constexpr (read_only) {
    pref.resize(n+1);
    for (long long i = 0; i < n; ++i) {
      pref[i+1] = pref[i]+a[i];
      if (a[i]) positions.push_back(i);
    }
  }
  auto rank1 = [&](long long p) {
    if constexpr (read_only) return pref[p];
    else return static_cast<long long>(std::count(a.begin(),a.begin()+p,1));
  };
  auto select1 = [&](long long k) -> long long {
    if (k >= ones) return a.size();
    if constexpr (read_only) return positions[k];
    else {
      for (long long j = 0; j < static_cast<long long>(a.size()); ++j)
        if (a[j] && k-- == 0) return j;
      return a.size();
    }
  };
  for (long long j = 0; j < q; ++j) {
    long long t = 0;
    if constexpr (op == Op::rank_pair) t = 1;
    if constexpr (op == Op::access_rank) t = 2;
    if constexpr (op == Op::select) t = 3;
    if constexpr (op == Op::insert) t = 4;
    if constexpr (op == Op::erase) t = 5;
    if constexpr (op == Op::set) t = 6;
    if constexpr (op == Op::mixed) {
      // rank_pair 30%、挿入/削除 各20%、access_rank 10%、
      // select / set 各10%。1層の Wavelet Matrix に近い更新と探索の混合。
      const auto r = rng()%10;
      t = r<3 ? 1 : r<5 ? 4 : r<7 ? 5 : r<8 ? 2 : r<9 ? 3 : 6;
    }
    const long long m = a.size();
    long long p = rng()%(m+1), v = 0;
    if (t == 1) {
      if constexpr (PairRange == RankPairRange::local)
        v = std::min(m,p+1+static_cast<long long>(rng()%64));
      else if constexpr (PairRange == RankPairRange::random)
        v = rng()%(m+1);
      else
        v = j%2 ? std::min(m,p+static_cast<long long>(rng()%256)) : rng()%(m+1);
      if (p > v) std::swap(p,v);
    } else if (t == 3) p = rng()%(ones+1);
    else if (t == 2 || t == 5 || t == 6) p = rng()%m;
    if (t == 4 || t == 6) v = bit();
    in << t << ' ' << p << ' ' << v << '\n';
    if (t == 0) out << rank1(p) << " 0\n";
    else if (t == 1) out << rank1(p) << ' ' << rank1(v) << '\n';
    else if (t == 2) out << static_cast<long long>(a[p]) << ' ' << rank1(p) << '\n';
    else if (t == 3) out << select1(p) << " 0\n";
    else if (t == 4) {
      out << rank1(p) << " 0\n";
      a.insert(a.begin()+p,static_cast<std::uint8_t>(v));
      ones += v;
    } else if (t == 5) {
      out << static_cast<long long>(a[p]) << ' ' << rank1(p) << '\n';
      ones -= a[p];
      a.erase(a.begin()+p);
    } else {
      out << static_cast<long long>(a[p]) << ' ' << rank1(p) << '\n';
      ones += v-a[p];
      a[p] = static_cast<std::uint8_t>(v);
    }
  }
  for (auto b : a) out << static_cast<long long>(b) << '\n';
  return in && out ? 0 : 1;
}

}  // namespace bit_vector_bench
