// https://judge.yosupo.jp/problem/persistent_unionfind
#include <iostream>
#include <vector>

#include "data-structure/persistent/persistent-union-find.hpp"

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  std::cin >> n >> q;
  std::vector<PersistentUnionFind<>> versions;
  versions.reserve(q + 1);
  versions.emplace_back(n);
  for (long long i = 0; i < q; ++i) {
    long long t, k, u, v;
    std::cin >> t >> k >> u >> v;
    const auto& base = versions[k + 1];
    if (t == 0) versions.push_back(base.merge(u, v));
    else {
      std::cout << base.same(u, v) << '\n';
      versions.push_back(base);
    }
  }
}
