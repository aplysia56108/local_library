#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "data-structure/persistent/persistent-sequence.hpp"

using S = PersistentSequenceWithOp<std::string,
    [](const auto& a, const auto& b) { return a + b; },
    [] { return std::string{}; }>;

void check(const S& t, const std::string& s) {
  assert(t.size() == static_cast<long long>(s.size()));
  assert(t.empty() == s.empty());
  assert(t.all_prod() == s);
  assert(t.all_reverse_prod() == std::string(s.rbegin(), s.rend()));
  for (long long i = 0; i < t.size(); ++i) assert(t[i] == s.substr(i, 1));
}

void test_branching() {
  std::mt19937_64 rng(992);
  std::vector<S> versions{S{}, S(std::vector<std::string>{"a", "b", "c"}), S(12, "x")};
  std::vector<std::string> oracle{"", "abc", std::string(12, 'x')};
  for (long long i = 0; i < 3000; ++i) {
    const auto k = rng() % versions.size();
    auto t = versions[k];
    auto s = oracle[k];
    const auto n = s.size();
    const auto l = rng() % (n + 1), r = l + rng() % (n - l + 1);
    const char x = 'a' + rng() % 26;
    switch (rng() % 7) {
      case 0:
        t = t.insert(l, std::string(1, x));
        s.insert(l, 1, x);
        break;
      case 1:
        if (l < n) { t = t.erase(l); s.erase(l, 1); }
        break;
      case 2:
        if (l < n) { t = t.set(l, std::string(1, x)); s[l] = x; }
        break;
      case 3:
        t = t.reverse(l, r);
        std::reverse(s.begin() + l, s.begin() + r);
        break;
      case 4: {
        auto [a, b] = t.split(l);
        check(a, s.substr(0, l));
        check(b, s.substr(l));
        t = b.merge(a);
        s = s.substr(l) + s.substr(0, l);
        break;
      }
      case 5: {
        const auto j = rng() % versions.size();
        if (n + oracle[j].size() <= 160) {
          t = t.merge(versions[j]);
          s += oracle[j];
        }
        break;
      }
      default:
        t = t.reverse();
        std::reverse(s.begin(), s.end());
    }
    check(t, s);
    versions.push_back(t);
    oracle.push_back(s);
    const auto j = rng() % versions.size();
    check(versions[j], oracle[j]);
    const auto p = rng() % (s.size() + 1), q = p + rng() % (s.size() - p + 1);
    const auto sub = s.substr(p, q - p);
    assert(t.prod(p, q) == sub);
    assert(t.reverse_prod(p, q) == std::string(sub.rbegin(), sub.rend()));
  }
  std::cerr << "branching sequence tests passed!\n";
}

void test_balancing() {
  PersistentSumSequence a;
  for (long long i = 0; i < 4000; ++i) a = a.insert(a.size(), i);
  const auto b = a.reverse();
  const auto c = a.merge(b);
  assert(c.size() == 8000);
  assert(c.get(3999) == 3999 && c.get(4000) == 3999);
  auto [l, r] = c.split(123);
  assert(l.size() == 123 && r.size() == 7877);
  assert(l.merge(r).all_prod() == c.all_prod());
  for (long long i = 0; i < 4000; ++i) a = a.erase(0);
  assert(a.empty() && b.size() == 4000);
  // 同一ルートを再利用して大きな論理列を作っても木は平衡。
  auto d = PersistentSumSequence(1, 1);
  for (long long i = 0; i < 40; ++i) d = d.merge(d);
  assert(d.size() == (1LL << 40));
  assert(d.set(d.size() - 1, 2).all_prod() == d.size() + 1);
  std::cerr << "balancing and shared merge tests passed!\n";
}

int main() {
  test_branching();
  test_balancing();
  std::cerr << "persistent sequence tests all passed!\n";
}
