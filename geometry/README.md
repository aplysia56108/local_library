# 凸包 (Convex Hull)

`#include "geometry/convex-hull.hpp"`

Andrew の monotone chain により静的な点集合の凸包を構築する。

```cpp
using P = std::pair<long long, long long>;
std::vector<P> points{{0, 0}, {2, 0}, {2, 2}, {0, 2}, {1, 0}, {1, 1}};

auto hull = convex_hull(points);
// {(0,0), (2,0), (2,2), (0,2)}

auto boundary = convex_hull(points, true);
// {(0,0), (1,0), (2,0), (2,2), (0,2)}
```

## 仕様

- 座標型は 64 bit 以下の整数型または浮動小数点型。
- 戻り値は辞書順最小（x 最小、同値なら y 最小）の点から始まる反時計回りの点列。
- 入力の重複点は除去し、戻り値で始点を末尾に重ねない。
- 第 2 引数 `include_collinear` はデフォルトで false（頂点のみ）。
  true の場合は辺上の点も含む。
- 空集合・1 点の場合は、そのまま相異点を返す。
- 全点共線の場合は false で両端点、true で全相異点を辞書順に返す。
- 座標を整数として扱う場合、差は符号付き 128 bit、外積の各積の
  絶対値は符号なし 128 bit で計算する。積同士を比較するので
  `long long` / `unsigned long long` の全値域でも符号判定が厳密。
- 浮動小数点型では `long double` で計算し EPS は使用しない。
  有限値かつ途中計算がオーバーフローしない前提で、
  ほぼ共線の場合は丸めによる判定誤差があり得る。
- 入力を値渡しする。不要になった入力は `convex_hull(std::move(points))`
  とすることで入力のコピーを避けられる。

## 計算量

N 点に対して時間 O(N log N)、空間 O(N)。
ソート後の凸包構築は O(N)。

## Verify

- [Library Checker: Static Convex Hull](https://judge.yosupo.jp/problem/static_convex_hull)
- [AOJ: Convex Hull](https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_A)
