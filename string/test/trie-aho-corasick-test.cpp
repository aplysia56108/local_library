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
  std::vector<ll> ids;
  for (const auto& p : patterns) {
    ll v = trie.insert(p);
    assert(v == trie.find(p));
    ids.push_back(v);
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
  const auto [cnt,end] = ac.match(text);
  assert(end == v);
  const auto [by_id,end2] = ac.match(text,ids);
  assert(end2 == end);
  // Every terminal/prefix node is counted once per occurrence, even with
  // duplicate registrations. Include the empty string in all test cases.
  ll total = 0;
  for (ll i = 0; i < static_cast<ll>(patterns.size()); ++i) {
    ll expected = 0;
    for (ll j = 1; j <= static_cast<ll>(text.size()); ++j)
      expected += text.substr(0,j).ends_with(patterns[i]);
    assert(cnt[ids[i]] == expected);
    assert(by_id[i] == expected);
    total += expected;
  }
  assert((ac.move(text) == std::pair<ll,ll>{total,end}));
  const auto [with_initial,end3] = ac.match(text,0,true);
  assert(end3 == end);
  assert(cnt[0] == static_cast<ll>(text.size()));
  assert(with_initial[0] == static_cast<ll>(text.size())+1);
  for (ll j = 1; j < ac.size(); ++j) assert(with_initial[j] == cnt[j]);
  assert(ac.move(text,0,true).first == total + trie[0].terminal);

  // Verify continuation from every split, including empty chunks.
  for (ll split=0;split<=static_cast<ll>(text.size());++split) {
    const auto [left,mid] = ac.match(text.substr(0,split));
    const auto [right,last] = ac.match(text.substr(split),mid);
    assert(last == end);
    for (ll j=0;j<ac.size();++j) assert(left[j]+right[j]==cnt[j]);
    const auto [sum1,m1] = ac.move(text.substr(0,split));
    const auto [sum2,m2] = ac.move(text.substr(split),m1);
    assert(sum1+sum2==total && m1==mid && m2==end);
    if (split < static_cast<ll>(text.size())) {
      auto [one,new_state]=ac.move(text[split],mid);
      assert(new_state==ac.step(mid,text[split]) && one==ac.match_count(new_state));
    }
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
