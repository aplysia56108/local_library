#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>
#include <fstream>
#include <limits>
#include <random>
#include <vector>

namespace wavelet_bench {

enum class Operation { build, access, kth, freq };

// 独立した永続セグメント木で、各 prefix の値の頻度を管理する。
// Wavelet Matrix に依存せず、任意の区間の期待値を O(log N) で生成する。
class Reference {
  struct Node {
    long long left = 0, right = 0, count = 0;
  };
  std::vector<Node> nodes{{}};
  std::vector<long long> values, roots{0};

  long long add(long long prev, long long l, long long r, long long p) {
    const auto id = static_cast<long long>(nodes.size());
    nodes.push_back(nodes[prev]);
    ++nodes[id].count;
    if (r-l > 1) {
      const auto m = l + (r-l)/2;
      if (p < m) nodes[id].left = add(nodes[prev].left, l, m, p);
      else nodes[id].right = add(nodes[prev].right, m, r, p);
    }
    return id;
  }

  long long prefix(long long a, long long b, long long l, long long r,
                   long long p) const {
    if (p <= l || a == b) return 0;
    if (r <= p) return nodes[b].count - nodes[a].count;
    const auto m = l + (r-l)/2;
    return prefix(nodes[a].left, nodes[b].left, l, m, p)
         + prefix(nodes[a].right, nodes[b].right, m, r, p);
  }

  long long less(long long l, long long r, long long x) const {
    const auto p = std::lower_bound(values.begin(), values.end(), x) - values.begin();
    return prefix(roots[l], roots[r], 0, values.size(), p);
  }

 public:
  explicit Reference(const std::vector<long long>& a) : values(a) {
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    nodes.reserve(1 + a.size() * (std::bit_width(values.size()) + 1));
    roots.reserve(a.size() + 1);
    for (auto x : a) {
      const auto p = std::lower_bound(values.begin(), values.end(), x) - values.begin();
      roots.push_back(add(roots.back(), 0, values.size(), p));
    }
  }

  long long kth(long long l, long long r, long long k) const {
    auto a = roots[l], b = roots[r];
    long long s = 0, t = values.size();
    while (t-s > 1) {
      const auto m = s + (t-s)/2;
      const auto u = nodes[a].left, v = nodes[b].left;
      const auto cnt = nodes[v].count - nodes[u].count;
      if (k < cnt) {
        a = u;
        b = v;
        t = m;
      } else {
        k -= cnt;
        a = nodes[a].right;
        b = nodes[b].right;
        s = m;
      }
    }
    return values[s];
  }

  long long freq(long long l, long long r, long long x, long long y) const {
    return x < y ? less(l, r, y) - less(l, r, x) : 0;
  }
};

template <Operation op, bool Wide>
signed generate() {
  constexpr long long n = 100000, q = 100000;
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  std::mt19937_64 rng(489);
  auto random_value = [&]() -> long long {
    if constexpr (Wide) return std::bit_cast<long long>(rng());
    else return static_cast<long long>(rng() % 200001) - 100000;
  };

  std::vector<long long> a(n);
  for (auto& x : a) x = random_value();
  if constexpr (Wide) {
    a.front() = lo;
    a.back() = hi;
  } else {
    a.front() = -100000;
    a.back() = 100000;
  }

  std::ofstream in("in.txt"), out("out.txt");
  in << n << ' ' << (op == Operation::build ? 0 : q) << '\n';
  for (auto x : a) in << x << '\n';

  if constexpr (op == Operation::build) {
    for (auto x : a) out << x << '\n';
  } else if constexpr (op == Operation::access) {
    for (long long i = 0; i < q; ++i) {
      const auto p = rng() % n;
      in << p << '\n';
      out << a[p] << '\n';
    }
  } else {
    const Reference ref(a);
    for (long long i = 0; i < q; ++i) {
      long long l = rng() % n, r = rng() % n;
      if (l > r) std::swap(l,r);
      ++r;
      if constexpr (op == Operation::kth) {
        const auto k = rng() % (r-l);
        in << l << ' ' << r << ' ' << k << '\n';
        out << ref.kth(l,r,k) << '\n';
      } else {
        auto x = random_value(), y = random_value();
        if (x > y) std::swap(x,y);
        // 空区間、空の値域、範囲外のしきい値も混ぜる。
        if (i % 16 == 0) r = l;
        if (i % 16 == 1) x = y;
        if (i % 16 == 2) x = lo;
        if (i % 16 == 3) y = hi;
        in << l << ' ' << r << ' ' << x << ' ' << y << '\n';
        out << ref.freq(l,r,x,y) << '\n';
      }
    }
  }
  return in && out ? 0 : 1;
}

}  // namespace wavelet_bench
