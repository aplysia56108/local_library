# 暗黙グラフの BFS / 0-1 BFS

全状態に対して辺を保存する代わりに、訪れた状態から遷移を列挙する。

```cpp
#include "graph/implicit-bfs.hpp"

auto d = implicit_bfs(10, {0}, [](long long v, auto emit) {
  if (v + 1 < 10) emit(v + 1);
  if (v * 2 < 10) emit(v * 2);
});

auto z = implicit_bfs01<true>(10, {0, 2}, [](long long v, auto emit) {
  if (v + 1 < 10) emit(v + 1, 1);
  if (v * 2 < 10) emit(v * 2, 0);
});
auto path = z.get_path(8);
```

- 0-indexed の状態 ID、単一始点も `{s}`、多始点も指定可能。空・重複始点可。
- `implicit_bfs` は全辺コスト 1、`implicit_bfs01` は 0 または 1。
- `expand(v, emit)` 内で同期的に遷移を列挙する。
- 戻り値は `dist`、`operator[]`、`is_reachable(v)` を持つ。未到達値は Dijkstra と同じ `INF`。
- 親配列はデフォルトでは確保しない。`<true>` を指定すると `parent` と `get_path(v)` が利用できる。
- 計算量は状態数 N、始点列の長さ S、列挙される辺数 E として O(N+S+E) 時間・O(N) 空間。遷移列挙自体のコストを除く。

検証例: [ABC339 D](verify/abc339-d.cpp)。
