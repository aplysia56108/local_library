# 木の直径

```cpp
#include "graph/tree-diameter.hpp"

Graph<long long> g(3);
g.add_edge(0, 1, 2, true);
g.add_edge(1, 2, 3, true);
TreeDiameter d(g);
auto l = d.length; // 5
auto p = d.path;   // a から b への頂点列
```

- `a,b`: 直径の両端、`length`: 直径の重み和。
- `dist_a[v],dist_b[v]`: 端点から v までの距離。
- `path`: a から b の順の頂点列（両端を含む）。
- 非負重みの無向木を3回走査する。すべて O(N) 時間・空間。
- 同距離なら始点自身を除く最小の頂点番号を選ぶ。任意頂点の最遠頂点を特定の番号順で選べるとは限らない。
- 空木では端点 -1、長さ 0、配列は空。単点では両端とも 0。
- 無重み木なら直径パスの中央1頂点（直径の辺数が偶数）または中央2頂点（奇数）から中心を求められる。

検証例: [ABC361 E](verify/abc361-e.cpp)。
