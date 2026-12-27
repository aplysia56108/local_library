# 幾何ライブラリ (Geometry)

## Point

`#include "geometry/point.hpp"`

デフォルト座標型は `long long`。2 次元の点・ベクトルを表す集約型。

```cpp
Point<> a{3, 4}, b{-2, 5};
auto v = b - a;             // Point<>{-5, 1}
auto d = dot(a, b);         // 14
auto r = cross(a, b);       // 23
auto s = norm2(a);          // 25
auto t = distance2(a, b);   // 26
auto p = rotate90(a);       // Point<>{-4, 3}
auto q = a * 0.5L;          // Point<long double>{1.5, 2}
```

- `x`, `y` は公開メンバ。比較は辞書順で、`==` や比較演算に EPS は用いない。
- 単項 +/-、加減算、スカラー倍・除算と対応する代入演算を利用できる。
  加減算は同一座標型、スカラー倍・除算は座標型とスカラー型の共通型を返す。
  複合代入は座標型を変えない（整数 Point への浮動小数点スカラーによる複合代入は不可）。
  座標、スカラー、結果が演算に用いる型に収まることを前提とする。
  整数除算は 0 方向への切り捨て。
- `cast<U>()` は座標型を明示的に変換する。変換後の値が U に収まること。
- `val()` は `std::pair<T, T>` を返す。
  `utility/io.hpp` の `io_via_val` による出力、および入力演算子に対応する。
  `utility/io.hpp` を従来どおり先に include すれば、`vector<Point<>>` も入出力できる。
- `dot`, `cross`, `norm2`, `distance2` の戻り値は整数なら符号付き
  `__int128`、浮動小数点なら `long double`。
  `cross(a,b,c)` は 3 点の (b-a) × (c-a) を差から拡張して計算する。
  各積と和・差が戻り値の型に収まることを要求する。
  例えばすべての整数座標の絶対値が 2^62-1 以下なら、
  これらの演算の途中計算は符号付き 128 bit に収まる。
  ただし Point 自体の加減算・負号・90 度回転は座標型の値域に従う。
- `norm`, `distance` は `long double` で長さ・距離を返す。
  `rotate90` は同一座標型で反時計回りに 90 度回転、
  `rotate(p, theta)` は `Point<long double>` で任意角度（ラジアン）回転。
- 円周上の角度や距離など実数を求める演算には、浮動小数点の丸め誤差がある。

各操作の時間・補助空間計算量は O(1)。

多角形の面積・凸性・内外判定・格子点数は [多角形のドキュメント](polygon-README.md) を参照。

### 向き判定

```cpp
auto o = orientation(a, b, Point<>{0, 0}); // +1 / 0 / -1
auto c = ccw(a, b, Point<>{0, 0});         // 5 種類の分類
```

`orientation(a,b,c)` は (b-a) × (c-a) の符号を返す。
反時計回り +1、共線 0、時計回り -1。
`std::pair<T,T>` も受け付ける。

`ccw(a,b,c)` は共線の場合も分類する。

| 戻り値 | 意味 |
| --- | --- |
| +1 | 反時計回り |
| -1 | 時計回り |
| +2 | a より後方（ONLINE_BACK） |
| -2 | b より前方（ONLINE_FRONT） |
| 0 | 線分 ab 上（ON_SEGMENT） |

a == b の場合は c == a なら 0、それ以外は -2 とする。

整数座標の向き判定と CCW は 64 bit の全値域で厳密。
外積の値自体を求める操作の値域制約とは異なる。
浮動小数点座標は有限値・途中計算がオーバーフローしないことを前提とし、
EPS は使用せず、ほぼ共線の場合は丸め誤差があり得る。

## 凸包 (Convex Hull)

`#include "geometry/convex-hull.hpp"`

Andrew の monotone chain により静的な点集合の凸包を構築する。

```cpp
using P = std::pair<long long, long long>;
std::vector<P> points{{0, 0}, {2, 0}, {2, 2}, {0, 2}, {1, 0}, {1, 1}};

auto hull = convex_hull(points);
// {(0,0), (2,0), (2,2), (0,2)}

auto boundary = convex_hull(points, true);
// {(0,0), (1,0), (2,0), (2,2), (0,2)}

std::vector<Point<>> ps{{0, 0}, {2, 0}, {2, 2}, {0, 2}};
auto point_hull = convex_hull(std::move(ps)); // vector<Point<>>
```

### 仕様

- 入力は `std::vector<std::pair<T,T>>` または `std::vector<Point<T>>`。
  戻り値は入力と同じ型。座標型は 64 bit 以下の整数型または浮動小数点型。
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

### 計算量

N 点に対して時間 O(N log N)、空間 O(N)。
ソート後の凸包構築は O(N)。

### Verify

- [Library Checker: Static Convex Hull](https://judge.yosupo.jp/problem/static_convex_hull)
- [AOJ: Convex Hull](https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_A)
