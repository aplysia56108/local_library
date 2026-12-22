#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <vector>

#include "data-structure/integer-set/integer-set.hpp"

template <class S, class Ref>
void check(const S& s, const Ref& ref, typename S::key_type x) {
  using K = typename S::key_type;
  assert(s.size() == ref.size());
  assert(s.empty() == ref.empty());
  assert(std::equal(s.begin(), s.end(), ref.begin(), ref.end()));
  assert(std::equal(s.rbegin(), s.rend(), ref.rbegin(), ref.rend()));
  assert(s.nth(s.size()) == s.end());
  assert(s.bbegin() + 1 == s.begin());
  assert(s.begin() - 1 == s.bbegin());
  assert(s.end() - s.begin() == static_cast<std::ptrdiff_t>(s.size()));
  assert(s.end() - s.bbegin() == static_cast<std::ptrdiff_t>(s.size()) + 1);
  const auto rlo = ref.lower_bound(x), rhi = ref.upper_bound(x);
  const auto [lo, hi] = s.equal_range(x);
  assert(lo == s.lower_bound(x) && hi == s.upper_bound(x));
  assert(lo == s.min_ge(x) && hi == s.min_gt(x));
  assert((lo == s.end()) == (rlo == ref.end()));
  assert((hi == s.end()) == (rhi == ref.end()));
  if (lo != s.end()) assert(*lo == *rlo);
  if (hi != s.end()) assert(*hi == *rhi);
  assert(s.order_of_key(x) == static_cast<std::size_t>(std::distance(ref.begin(), rlo)));
  assert(lo - s.begin() == static_cast<std::ptrdiff_t>(s.order_of_key(x)));
  assert(s.count(x) == ref.count(x));
  assert(s.contains(x) == ref.contains(x));
  assert((s.find(x) != s.end()) == ref.contains(x));
  if (s.contains(x)) assert(s.find(x) == lo);
  assert(s.max_lt(x) == lo - 1 && s.max_le(x) == hi - 1);
  if (rlo == ref.begin()) assert(s.max_lt(x) == s.bbegin());
  else assert(*s.max_lt(x) == *std::prev(rlo));
  if (rhi == ref.begin()) assert(s.max_le(x) == s.bbegin());
  else assert(*s.max_le(x) == *std::prev(rhi));

  if (!s.empty()) {
    const auto k = static_cast<std::make_unsigned_t<K>>(x) % s.size();
    const auto it = s.nth(k);
    assert(*it == *std::next(ref.begin(), k));
    assert(it == s.begin() + k);
    assert(it - s.begin() == static_cast<std::ptrdiff_t>(k));
    assert(s.begin()[k] == s[k]);
    auto xor_value = [x](K y) {
      using U = std::make_unsigned_t<K>;
      return static_cast<U>(static_cast<U>(x) ^ static_cast<U>(y));
    };
    auto comp = [&](K a, K b) { return xor_value(a) < xor_value(b); };
    assert(s.min_xor_key(x) == *std::min_element(ref.begin(), ref.end(), comp));
    assert(s.max_xor_key(x) == *std::max_element(ref.begin(), ref.end(), comp));
  }
}

template <class K, bool Multi>
void random_test() {
  using S = IntegerOrderedSet<K, Multi>;
  using R = std::conditional_t<Multi, std::multiset<K>, std::set<K>>;
  static_assert(std::bidirectional_iterator<typename S::iterator>);
  S s;
  R ref;
  std::mt19937_64 rng(489);
  const auto min = std::numeric_limits<K>::min(), max = std::numeric_limits<K>::max();
  auto random_key = [&]() -> K {
    switch (rng() % 5) {
      case 0: return min;
      case 1: return max;
      case 2: return static_cast<K>(rng() % 21 - 10);
      case 3: return static_cast<K>(rng() & 0xffff);
      default: return std::bit_cast<K>(static_cast<std::make_unsigned_t<K>>(rng()));
    }
  };
  for (long long i = 0; i < 2500; ++i) {
    const K x = random_key();
    switch (rng() % 6) {
      case 0:
      case 1:
      case 2: {
        const auto [it, inserted] = s.insert(x);
        if constexpr (Multi) {
          ref.insert(x);
          assert(inserted);
        } else assert(ref.insert(x).second == inserted);
        assert(*it == x && it == s.lower_bound(x));
        break;
      }
      case 3: {
        const bool single = rng() % 2;
        const auto n = ref.count(x);
        if (single && n) ref.erase(ref.find(x));
        else ref.erase(x);
        assert(s.erase(x, single) == (single && n ? 1 : n));
        break;
      }
      case 4: {
        if (s.empty()) break;
        const auto p = rng() % s.size();
        const auto next = ref.erase(std::next(ref.begin(), p));
        const auto it = s.erase(s.nth(p));
        assert((it == s.end()) == (next == ref.end()));
        if (next != ref.end()) assert(*it == *next);
        assert(it == s.nth(p));
        break;
      }
      case 5: {
        if (i % 25 == 0) {
          s.clear();
          ref.clear();
        }
        break;
      }
    }
    check(s, ref, x);
    check(s, ref, random_key());
  }
  S copied(s), assigned;
  assigned = copied;
  check(copied, ref, min);
  check(assigned, ref, max);
  S moved(std::move(copied));
  assert(copied.empty());
  copied.insert(min);
  check(moved, ref, max);
  assigned = std::move(moved);
  check(assigned, ref, min);
  assigned.assign(ref.begin(), ref.end());
  check(assigned, ref, max);
  assigned.rebuild();
  check(assigned, ref, min);

  std::cerr << "random tests passed!\n";
}

void iterator_test() {
  IntegerSet<> s;
  s.insert(7);
  const auto it = s.begin(), before = s.bbegin(), end = s.end();
  for (long long i = -1000; i <= 1000; ++i) s.insert(i);
  for (long long i = -1000; i < 0; ++i) s.erase(i);
  assert(*it == 7 && it - s.begin() == 7);
  assert(*(it + 1) == 8 && *(it - 1) == 6);
  assert(before + 1 == s.begin() && end == s.end());
  for (long long i = 0; i <= 1000; ++i) {
    if (i != 7) s.erase(i);
  }
  assert(it == s.begin() && s.size() == 1);
  assert(s.erase(it) == end && s.empty());
  assert(before + 1 == end && end - 1 == before);

  IntegerMultiSet<> m;
  m.insert(0);
  m.insert(2);
  const auto stable = m.find(2);
  for (long long i = 0; i < 1000; ++i) m.insert(1);
  assert(stable - m.begin() == 1001);
  auto next = m.erase(m.nth(500));
  assert(*next == 1 && next - m.begin() == 500);
  assert(m.erase(1) == 999);
  assert(stable - m.begin() == 1 && *stable == 2);
  assert(m.erase(2, true) == 1);
  std::cerr << "iterator tests passed!\n";
}

signed main() {
  random_test<long long, false>();
  random_test<long long, true>();
  random_test<unsigned long long, false>();
  random_test<unsigned long long, true>();
  random_test<std::int8_t, false>();
  random_test<std::uint8_t, true>();
  iterator_test();
  std::cerr << "All IntegerSet tests passed!\n";
}
