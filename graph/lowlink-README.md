# Lowlink

```cpp
Lowlink l(g);
auto bridges = l.bridge_ids;
auto points = l.articulation_points;
auto c = l.components_after_removal[v];
```

- 無向 Graph の各無向辺に一意の ID を持たせる（既定の add_edge 自動 ID で可）。
- `ord`, `low`: DFS の順番と lowlink 値。
- `bridge_ids`: 橋の辺 ID（順序の保証なし）。
- `articulation_points`: 関節点の頂点番号（昇順）。
- `component_count`: グラフ全体の成分数。
- `components_after_removal[v]`: v を除いた後のグラフ全体の成分数。孤立点の削除で 1 減る。
- 多重辺は親の辺 ID によって区別する。自己ループ・非連結・空グラフに対応。
- 再帰を使わず O(V+E) 時間・空間。

検証例: [ABC075 C](verify/abc075-c.cpp)。
