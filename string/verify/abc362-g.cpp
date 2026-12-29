#include <iostream>
#include <string>
#include <vector>

#include "string/aho-corasick.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  std::string s;
  long long q;
  std::cin >> s >> q;

  Trie<> trie;
  std::vector<long long> ids(q);
  for (auto& id : ids) {
    std::string t;
    std::cin >> t;
    id = trie.insert(t);
  }

  AhoCorasick ac(trie);
  const auto [counts, state] = ac.match(s, ids);
  for (auto count : counts) std::cout << count << '\n';
}
