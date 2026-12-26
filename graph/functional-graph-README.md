# Functional Graph

`graph/functional-graph.hpp` は各頂点から出る辺がちょうど1本のグラフを O(N) で分解する。
K 歩先や経路のモノイド積が必要な場合は既存の Doubling と組み合わせる。

```cpp
FunctionalGraph g(std::vector<long long>{1, 2, 1, 2, 4});
auto n = g.reachable_count(0); // 3
auto d = g.depth[0];          // 1
auto v = g.entry[0];          // 1
```

- `cycles[id]`: 閉路の頂点を遷移順に格納（最後の次は最初）。
- `cycle_id[v]`: 最終的に到達する閉路の番号。
- `pos[v]`: 閉路内の添字。閉路外は -1。入口の添字は `pos[entry[v]]`。
- `entry[v]`, `depth[v]`: 閉路への入口とそれまでの辺数。閉路上では自分自身と 0。
- `peel_order`: 閉路外の頂点を入次数0から取り除く順序。逆順なら後続の情報を伝播できる。
- `reachable_count(v)`: v 自身を含めて到達できる異なる頂点の個数。

閉路の番号や先頭頂点の選択順には依存しないこと。全遷移が有効な頂点番号であることが前提（-1 終端は非対応）。
空グラフ・自己ループ・複数成分に対応する。

検証例: [ABC357 E](verify/abc357-e.cpp)。
