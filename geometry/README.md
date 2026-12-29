# 幾何ライブラリ (Geometry)

最近点対・最遠点対と厳密な距離比較は [専用ドキュメント](point-pair-README.md) を参照。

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

## 三角形 (Triangle)

外心・内心・垂心・重心・外接円・内接円は [三角形のドキュメント](triangle-README.md) を参照。

## 直線・線分 (Line / Segment)

`#include "geometry/line.hpp"` / `#include "geometry/segment.hpp"`

```cpp
Line<> l{{0, 0}, {3, 0}};  // 無限直線
Segment<> s{{0, 0}, {3, 0}}, t{{1, -1}, {1, 1}};
Point<> p{2, 3};

bool b = intersects(s, t);             // true
auto k = intersection_kind(s, t);     // IntersectionKind::Point
auto q = intersection_point(s, t);    // optional<Point<long double>>: (1, 0)
auto proj = projection(l, p);         // (2, 0)
auto closest = closest_point(s, p);   // (2, 0)
auto d = distance(s, p);               // 3
```

- `Line<T>` は異なる 2 点 `a,b` を通る無限直線。幾何演算には
  `valid()`（a != b）が必要。デフォルト構築後に入力・代入できる。
- `Segment<T>` は両端点を含む閉線分。長さ 0 の線分も有効。
  `degenerate()` で長さ 0 を判定し、非退化の場合は `line()` で支持直線を得る。
- 両型は `Point` と同様、`utility/io.hpp` で 4 座標を入出力できる。
- テンプレート引数は `Point` と同じ。2 つの図形・点を指定する操作は同一座標型を使用する。
- 各操作の時間・補助空間計算量は O(1)。

### API

| API | 意味 |
| --- | --- |
| `contains(l,p)`, `contains(s,p)` | 点が直線・閉線分上にあるか |
| `is_parallel(l,m)` | 2 直線が平行（一致を含む）か |
| `is_orthogonal(l,m)` | 2 直線が直交するか |
| `intersects(x,y)` | 共通点があるか（端点接触を含む） |
| `intersection_kind(x,y)` | 交差の分類 |
| `intersection_point(x,y)` | 唯一の交点、なければ nullopt |
| `overlap_segment(s,t)` | 正の長さの共通線分を元の座標型で返す。端点は辞書順 |
| `projection(l,p)` | 垂線の足 |
| `reflection(l,p)` | 直線に関する反射点 |
| `closest_point(s,p)` | 線分上で点に最も近い点 |
| `distance(x,y)` | 点・直線・線分の最短距離（引数順は任意） |
| `length(s)` | 線分の長さ |

交差 API は直線・直線、直線・線分、線分・線分に対応。
交差分類の戻り値は `IntersectionKind::None`（共通部分なし）、
`Point`（1 点のみ）、`Overlap`（正の長さの線分または一致する直線）。
`intersection_point` は `Point` の場合にのみ交点を返し、重複の場合は nullopt。
`overlap_segment` は正の長さの重複のみを返し、1 点接触の場合は nullopt。

### 精度

- 整数座標の交差・包含・平行・直交判定は符号付き・符号なし 64 bit の全値域で厳密。
  数値の外積・内積を符号付き 128 bit に収める必要はない。
- 交点・射影・反射・最近点は `Point<long double>`、距離・長さは `long double`。
  整数入力では巨大な積の差を整数のまま計算してから浮動小数点に変換し、桁落ちを軽減する。
  返却値自体の丸め誤差は残るため、有理数として厳密な交点を返す API ではない。
- 浮動小数点入力は有限値かつ途中計算にオーバーフロー・アンダーフローがないことを前提とする。
  EPS は用いないため、ほぼ平行・共線の場合の判定精度は保証しない。

### Verify

- [AOJ: Projection (CGL_1_A)](https://onlinejudge.u-aizu.ac.jp/problems/CGL_1_A)
- [AOJ: Reflection (CGL_1_B)](https://onlinejudge.u-aizu.ac.jp/problems/CGL_1_B)
- [AOJ: Parallel/Orthogonal (CGL_2_A)](https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_A)
- [AOJ: Intersection (CGL_2_B)](https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_B)
- [AOJ: Cross Point (CGL_2_C)](https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_C)
- [AOJ: Distance (CGL_2_D)](https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_D)

## 凸包 (Convex Hull)

`#include "geometry/convex-hull.hpp"`

Andrew の monotone chain により静的な点集合の凸包を構築する。

点が追加される場合は [動的凸包 (Dynamic Convex Hull)](dynamic-convex-hull-README.md) を参照。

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

## 凸多角形の切断・共通部分

[凸多角形の切断・共通部分のドキュメント](convex-cut-README.md) を参照。

## 偏角ソート (Polar Sort)

`#include "geometry/polar-sort.hpp"`

```cpp
std::vector<Point<>> p{{1, 1}, {-1, 0}, {0, 0}, {0, -1}};

polar_sort(p);  // (0,-1), (0,0), (1,1), (-1,0)

polar_sort<PolarOrder::Unsigned>(p);  // (0,0), (1,1), (-1,0), (0,-1)

// Point{2,3} を中心として、同じ偏角なら中心に近い順にする。
polar_sort<PolarOrder::Signed, true>(p, Point<>{2, 3});

// std::sort 等に比較関数だけを渡すことも可能。
std::sort(p.begin(), p.end(), PolarLess<>{});
```

- `polar_sort` は点列をその場でソートする。`Point<T>` と
  `std::pair<T,T>` に対応し、重複点も保持する。
- 偏角は反時計回りに比較する。テンプレート引数 `Order` は
  `PolarOrder::Signed`（既定、-π < θ ≤ π）、
  `PolarOrder::Unsigned`（0 ≤ θ < 2π）を指定できる。
- 中心そのものの偏角は 0 とする。負の x 軸は π。
- 第 2 テンプレート引数 `NearFirst` の既定値は false。
  同じ偏角の点は比較関数上で同値となるため、順序を固定する必要があれば
  `std::stable_sort` を使う。true の場合は同じ偏角なら中心に近い順になる。
- 任意中心は `Point<T>` で指定し、省略時は原点。
- `PolarLess<T, Order, NearFirst>` は比較関数（集約型）。
  `PolarLess<>{center}` のように中心を指定できる。

### 精度

整数型は符号付き・符号なしとも 64 bit 以下の座標型の全値域で
厳密に比較する。偏角・距離の二乗は実際には求めない。
原点中心では 128 bit の積、任意中心では厳密な `orientation` を使う
（32 bit 以下なら任意中心でも直接計算）。
同じ半直線上の距離比較は辞書順で決定するので、
距離の二乗が 128 bit に収まらない場合も安全。

浮動小数点型では、外積の丸め誤差によって比較関数の厳密弱順序性が
破れることを避けるため、半平面と `atan2` による角度を比較する。
同じ角度で距離順を指定した場合は `hypot` による距離を比較する。
有限な座標と有限な座標差を要求し、角度・距離には丸め誤差がある。
EPS は使用しない。

### 計算量

比較 1 回 O(1)、ソート O(N log N)。補助空間は std::sort の実装に従う。

### Verify

- [Library Checker: Sort Points by Argument](https://judge.yosupo.jp/problem/sort_points_by_argument)

## 円 (Circle)

円の位置関係・交点・接線・共通接線、および最小包含円は
[円のドキュメント](circle-README.md) を参照。
