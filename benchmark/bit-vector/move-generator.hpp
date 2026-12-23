#pragma once

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <numeric>
#include <random>
#include <vector>

namespace bit_vector_move_bench {

template <bool Local>
signed generate() {
  constexpr long long n = 100000, q = 100000;
  std::mt19937_64 rng(489);
  std::vector<std::uint8_t> a(n);
  std::ofstream in("in.txt"), out("out.txt");
  in << n << ' ' << q << '\n';
  for (auto& x : a) {
    x = rng()%2;
    in << static_cast<long long>(x) << '\n';
  }
  for (long long j = 0; j < q; ++j) {
    const long long from = rng()%n;
    const long long to = Local
        ? std::clamp(from + static_cast<long long>(rng()%513)-256,0LL,n-1)
        : static_cast<long long>(rng()%n);
    const bool value = rng()%2;
    in << from << ' ' << to << ' ' << value << '\n';
    const auto old = a[from];
    const auto before = std::accumulate(a.begin(),a.begin()+from,0LL);
    a.erase(a.begin()+from);
    const auto after = std::accumulate(a.begin(),a.begin()+to,0LL);
    a.insert(a.begin()+to,value);
    out << static_cast<long long>(old) << ' ' << before << ' ' << after << '\n';
  }
  for (auto x : a) out << static_cast<long long>(x) << '\n';
  return in && out ? 0 : 1;
}

}  // namespace bit_vector_move_bench
