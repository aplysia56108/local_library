#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

signed main() {
  using Clock = std::chrono::steady_clock;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  if (!(std::cin >> n >> q) || n < 0 || q != 0) return 1;
  // 既にパック済みの入力を想定し、パックの費用は計測外とする。
  std::vector<std::uint64_t> packed(n / 64 + (n % 64 != 0));
  for (long long i = 0; i < n; ++i) {
    long long bit;
    if (!(std::cin >> bit) || (bit != 0 && bit != 1)) return 1;
    packed[i / 64] |= static_cast<std::uint64_t>(bit) << (i % 64);
  }

  DynamicBitVector<64> b;
  const auto begin = Clock::now();
  b.assign_packed(packed,n);
  const auto end = Clock::now();
  std::cerr << "BENCHMARK_NS="
            << std::chrono::duration_cast<std::chrono::nanoseconds>(end-begin).count()
            << '\n';
  for (long long i = 0; i < b.size(); ++i) std::cout << b[i] << '\n';
  return 0;
}
