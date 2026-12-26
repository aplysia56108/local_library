#include <iostream>
#include <string>
#include "string/trie.hpp"

signed main() {
  long long n;
  std::cin >> n;
  Trie<> t;
  while (n--) {
    std::string s;
    std::cin >> s;
    t.insert(s);
  }
  long long ans = 0;
  for (long long v = 1; v < t.size(); ++v)
    ans += t[v].pass * (t[v].pass - 1) / 2;
  std::cout << ans << '\n';
}
