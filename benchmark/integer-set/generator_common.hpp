#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>
#include <fstream>
#include <random>
#include <set>
#include <type_traits>
#include <vector>

namespace integer_set_bench {

enum class Op { insert, erase, lower_bound, access, rank, iterate, mixed };

template <bool Multi, long long Bits, Op op>
signed generate() {
  using Ref = std::conditional_t<Multi, std::multiset<long long>, std::set<long long>>;
  constexpr long long n = op == Op::insert ? 0 : (op == Op::erase ? 200000 : 100000);
  constexpr long long q = op == Op::iterate ? 0 : 100000;
  std::mt19937_64 rng(489);
  auto random_key = [&]() -> long long {
    if constexpr (Bits == 64) return std::bit_cast<long long>(rng());
    else return static_cast<long long>(rng() % (1ULL << Bits)) - (1LL << (Bits - 1));
  };
  std::ofstream in("in.txt"), out("out.txt");
  in << n << ' ' << q << '\n';
  Ref s;
  std::vector<long long> candidates;
  for (long long j = 0; j < n; ++j) {
    auto x = random_key();
    in << x << '\n';
    candidates.push_back(x);
    s.insert(x);
  }
  const std::vector<long long> sorted(s.begin(), s.end());
  auto existing_candidate = [&]() {
    return candidates.empty() ? random_key() : candidates[rng() % candidates.size()];
  };
  for (long long j = 0; j < q; ++j) {
    long long type = 0, x = random_key();
    if constexpr (op == Op::mixed) {
      // 30% insert, 30% erase (半数は全削除), 30% lower_bound, 10% count。
      const auto k = rng() % 10;
      type = k < 3 ? 0 : (k < 6 ? 1 + static_cast<long long>(rng() % 2) : (k < 9 ? 3 : 4));
      if ((type == 1 || type == 2) && j % 4 != 0) x = existing_candidate();
    } else if constexpr (op == Op::erase) {
      type = Multi && j % 2 ? 2 : 1;
      x = candidates[j];
    } else if constexpr (op == Op::lower_bound || op == Op::rank) {
      type = 3;
      if (j % 2 == 0) x = existing_candidate();
    } else if constexpr (op == Op::access) {
      type = 4;
      x = rng() % sorted.size();
    }
    in << type << ' ' << x << '\n';
    if constexpr (op == Op::access) out << 1 << ' ' << sorted[x] << '\n';
    else if constexpr (op == Op::rank)
      out << 1 << ' ' << (std::lower_bound(sorted.begin(), sorted.end(), x) - sorted.begin()) << '\n';
    else if (type == 0) {
      bool inserted = true;
      if constexpr (Multi) s.insert(x);
      else inserted = s.insert(x).second;
      if (inserted) candidates.push_back(x);
      out << 1 << ' ' << inserted << '\n';
    } else if (type == 1) {
      const auto it = s.find(x);
      out << 1 << ' ' << (it != s.end()) << '\n';
      if (it != s.end()) s.erase(it);
    } else if (type == 2) {
      out << 1 << ' ' << s.erase(x) << '\n';
    } else if (type == 3) {
      const auto it = s.lower_bound(x);
      out << (it != s.end()) << ' ' << (it == s.end() ? 0 : *it) << '\n';
    } else out << 1 << ' ' << s.count(x) << '\n';
  }
  if constexpr (op == Op::iterate)
    for (auto x : s) out << 1 << ' ' << x << '\n';
  for (auto x : s) out << x << '\n';
  return in && out ? 0 : 1;
}

}  // namespace integer_set_bench
