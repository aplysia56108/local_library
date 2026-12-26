#include <iostream>
#include <string>
#include <vector>

#include "graph/implicit-bfs.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<std::string> s(n);
  std::vector<long long> p;
  for (long long r = 0; r < n; ++r) {
    std::cin >> s[r];
    for (long long c = 0; c < n; ++c)
      if (s[r][c] == 'P') p.push_back(r * n + c);
  }
  const long long m = n * n;
  const long long dr[] = {1, -1, 0, 0}, dc[] = {0, 0, 1, -1};
  auto move = [&](long long v, long long d) {
    const long long r = v / n + dr[d], c = v % n + dc[d];
    return 0 <= r && r < n && 0 <= c && c < n && s[r][c] != '#'
        ? r * n + c : v;
  };
  auto dist = implicit_bfs(m * m, {p[0] * m + p[1]}, [&](long long v, auto emit) {
    for (long long d = 0; d < 4; ++d)
      emit(move(v / m, d) * m + move(v % m, d));
  });
  long long ans = dist.INF;
  for (long long i = 0; i < m; ++i) ans = std::min(ans, dist[i * m + i]);
  std::cout << (ans == dist.INF ? -1 : ans) << '\n';
}
