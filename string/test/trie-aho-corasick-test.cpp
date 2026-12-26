#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "string/trie.hpp"
#include "string/aho-corasick.hpp"

using ll = long long;

void check(const std::vector<std::string>& patterns, const std::string& text) {
  Trie<3> trie;
  for (const auto& p : patterns) {
    ll v = trie.insert(p);
    assert(v == trie.find(p));
  }
  for (ll l = 0; l <= static_cast<ll>(text.size()); ++l)
    for (ll r = l; r <= static_cast<ll>(text.size()); ++r) {
      const auto s = text.substr(l, r - l);
      ll pass = 0, terminal = 0;
      for (const auto& p : patterns) {
        pass += p.starts_with(s);
        terminal += p == s;
      }
      assert(trie.prefix_count(s) == pass);
      assert(trie.count(s) == terminal);
    }
  const AhoCorasick ac(trie);
  ll v = 0;
  for (ll i = 0; i <= static_cast<ll>(text.size()); ++i) {
    if (i) v = ac.step(v, text[i - 1]);
    ll expected = 0;
    for (const auto& p : patterns)
      expected += text.substr(0, i).ends_with(p);
    assert(ac.match_count(v) == expected);
    assert(ac.is_terminal(v) == (expected != 0));
    assert(0 <= ac.failure(v) && ac.failure(v) < ac.size());
  }
  assert(ac.size() == trie.size());
}

signed main() {
  check({}, "");
  check({}, "abca");
  check({""}, "abca");
  check({"a", "a", "ba", "ab", "aba", "baba", ""}, "ababa");
  std::mt19937_64 rng(1234);
  auto gen = [&](ll n) {
    std::string s(n, 'a');
    for (char& c : s) c += rng() % 3;
    return s;
  };
  for (ll t = 0; t < 250; ++t) {
    std::vector<std::string> p(rng() % 20);
    for (auto& s : p) s = gen(rng() % 8);
    check(p, gen(rng() % 24));
  }
  std::cerr << "Trie / Aho-Corasick tests all passed!\n";
}
