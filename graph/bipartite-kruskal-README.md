# 二部判定と最小全域森

```cpp
Bipartite b(g); // g は無向 Graph
auto ok = b.is_bipartite;
auto c = b.color[0];
auto n = b.counts[b.component[0]];

Kruskal k(g);
auto cost = k.total_cost;
auto ids = k.edge_ids;
auto connected = k.is_connected();
```

## Bipartite

- O(V+E) の BFS で、`color[v]` (0,1)、`component[v]`、`counts[id]`（両側の頂点数）を取得できる。
- 全体の `is_bipartite` と、成分ごとの `component_is_bipartite[id]` を返す。
- 非二部成分でも探索を完了する。非二部成分の色は探索木での色にすぎない。
- 空グラフ・孤立点・自己ループ・多重辺に対応。

## Kruskal

- `Kruskal(g)` は無向 Graph、`Kruskal(n, edges)` は無向辺リストを取る。
- ACL dsu で最小全域森を構成し、`total_cost`、`edges`、`edge_ids`、`component_count` を返す。
- 負辺、多重辺、自己ループ、非連結に対応。空グラフでの `is_connected()` は true。
- 辺 ID は入力に従う。同重み時は入力順の安定ソートを用いるが、Graph 構築時の入力順とは限らない。
- O(V + E log(E+2)) 時間、O(V+E) 空間。

検証例: [ABC282 D](verify/abc282-d.cpp)、[LC Minimum Spanning Tree](verify/lc-minimum-spanning-tree.cpp)。
