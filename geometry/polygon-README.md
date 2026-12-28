# 多角形 (Polygon)

`#include "geometry/polygon.hpp"`

`vector<Point<T>>` と `vector<pair<T,T>>` に対応。頂点は時計回りまたは反時計回りの巡回順で渡し、始点を末尾に重ねない。
座標型は 64 bit 以下の整数型または浮動小数点型。点の内外判定では多角形とクエリの点の型を揃える。

```cpp
std::vector<Point<>> p{{0, 0}, {4, 0}, {4, 2}, {2, 2}, {2, 4}, {0, 4}};
auto a2 = polygon_area2(p);                 // 24
auto a = polygon_area(p);                   // 12.0L
auto s = polygon_orientation(p);            // +1
bool cv = is_convex_polygon(p);             // false
auto loc = point_in_polygon(p, {1, 3});     // PointLocation::Inside
auto [i, b] = lattice_point_counts(p);       // 内部 5 点、境界 16 点
```

| 関数 | 戻り値・意味 | 時間 |
| --- | --- | --- |
| `polygon_signed_area2(p)` | 符号付き面積の 2 倍 | O(N) |
| `polygon_area2(p)` | 非負の面積の 2 倍 | O(N) |
| `polygon_area(p)` | 面積 (long double) | O(N) |
| `polygon_orientation(p)` | 反時計回り +1 / 時計回り -1 / 面積ゼロ 0 | O(N) |
| `is_convex_polygon(p, strict=false)` | 凸性。strict なら辺上の中間点も不可 | O(N) |
| `point_in_polygon(p,q)` | 内部・境界・外部 | O(N) |
| `lattice_boundary_points(p)` | 境界上の格子点数 | O(N log C) |
| `lattice_interior_points(p)` | 内部の格子点数 | O(N log C) |
| `lattice_point_counts(p)` | 内部と境界上の格子点数（構造体） | O(N log C) |

N: 頂点数、C: 座標差の最大値。すべて補助空間 O(1)。

## 数値型・前提

- 面積の 2 倍は整数座標なら符号付き `__int128`、浮動小数点なら `long double`。
  整数の面積は内部で 2 ワードの累積器を使用し、積や途中和が符号付き 128 bit を超えても厳密に加算する。
  最終結果が戻り値の型に収まらない場合、面積の 2 倍を返す二つの関数は `std::abort()` する。
  `polygon_area` はその制約なしに long double へ丸める。向き判定は整数座標の全値域で厳密。
- 面積・向きは靴紐公式を用い、3 点未満はゼロ。自己交差多角形では代数的な面積となる。
- 凸性・内外判定・Pick の定理は単純多角形（自己交差なし）を前提とし、その前提を検証しない。
  3 点未満・全点共線は凸性判定で false。
  内外判定は空集合を外、1 点・2 点は点・線分上のみ境界とする。
- 内外判定は整数座標の全値域で厳密。実数座標では EPS を使わず、入力・途中計算が有限であることを前提とする。
  ほぼ共線・ほぼ境界では丸め誤差があり得る。
- Pick の定理：整数座標の非退化単純多角形（穴なし）専用。
  境界数 B は辺ごとの gcd(|dx|, |dy|) の和、内部数 I は (|符号付き面積の 2 倍| + 2 - B)/2。
  格子点数は `unsigned __int128` で返し、64 bit 以下の整数座標の全値域に対応する。

`PointLocation` は scoped enum。数値は `Outside=0, Boundary=1, Inside=2`。

## 面積・重心の合成

[面積と一次モーメントの加減算・多角形の重心](area-moments-README.md) を参照。

## 凸多角形の内外判定

`#include "geometry/convex-polygon.hpp"`

```cpp
#include "geometry/convex-hull.hpp"
#include "geometry/convex-polygon.hpp"

auto hull = convex_hull(p);
auto loc = point_in_convex_polygon(hull, Point<>{3, 1});
```

厳密な凸多角形（中間の共線点・重複頂点なし）の巡回順の頂点列に対して、
先頭頂点から扇形を二分探索することで 1 クエリ O(log N) 時間、O(1) 補助空間。
前処理不要。どちらの向き・どの始点からでも利用可能。
凸性・順序は検証しない。辺上の中間点がある場合、先に `convex_hull(p)` 等で除去する。
0〜2 点は一般版と同じ扱い。

## Verify

- [AOJ CGL_3_A: Area](https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_A)
- [AOJ CGL_3_B: Is-Convex](https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_B)
- [AOJ CGL_3_C: Polygon-Point-Containment](https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_C)
- [ABC296 G: Polygon and Points](https://atcoder.jp/contests/abc296/tasks/abc296_g)
