# 円 (Circle)

`#include "geometry/circle.hpp"`

`Circle<T>` は中心 `center: Point<T>`、半径 `r: T` を持つ集約型。
デフォルトは long long。整数（64 bit 以下）・浮動小数点座標型に対応し、
半径は非負であることを要求する。`valid()`、`val()`、入力演算子は Point / Line と同様。

```cpp
Circle<> a{{0, 0}, 5}, b{{8, 0}, 3};
auto rel = circle_relation(a, b);   // CircleRelation::ExternallyTangent
auto p = intersection_points(a, b); // {(5,0)}
auto t = common_tangents(a, b);     // 3 本
bool ok = contains(a, Point<>{3, 4}); // true
```

| 関数 | 意味 |
| --- | --- |
| `circle_point_relation(c,p)` | 内部 / 円周上 / 外部 |
| `contains(c,p)` | 閉円板に点が含まれるか |
| `circle_relation(a,b)` | 2 円の位置関係 |
| `circle_line_intersection_count(c,l)` | 円周と無限直線の交点数 (0,1,2) |
| `intersects(c,l)`, `intersects(a,b)` | 円周が交わるか（円板の重なりではない） |
| `intersection_points(c,l)` | 円周と直線の交点 |
| `intersection_points(a,b)` | 2 円周の交点 |
| `tangent_points(c,p)` | 点 p を通る接線の接点 |
| `common_tangents(a,b)` | 2 円の共通接線 |
| `circle_area(c)`, `circumference(c)` | 円の面積・円周長 |

すべて O(1) 時間・補助空間（交点・接点の vector も最大 4 要素）。
円・直線・クエリ点は同一の座標型 T を使用する。
直線は異なる 2 点を通る無限直線。

## 位置関係と退化ケース

`CirclePointRelation` は Inside=-1, On=0, Outside=1。

| CircleRelation | 値 | 意味 |
| --- | ---: | --- |
| Contained | 0 | 一方が他方に完全に含まれる（円周は交わらない） |
| InternallyTangent | 1 | 内接 |
| Intersecting | 2 | 2 点で交差 |
| ExternallyTangent | 3 | 外接 |
| Separate | 4 | 離れている |
| Coincident | 5 | 同一円 |

半径 0 の場合も位置判定・交点取得は可能。内接・外接が同時に成立する場合は外接とする。
同じ中心・半径 0 の 2 円の交点は 1 点。同一の正半径円は無数に交わるため
`intersection_points` は空 vector を返す（一致は `circle_relation` で判定）。
円と直線の交点 2 点は直線の a から b に向かう順。円同士の交点は順序の保証なし。

## 接線

接線の取得は正半径の円を前提とする。
`tangent_points` は点が内部なら空、円周上ならその点 1 つ、外部なら 2 点を返す。
`common_tangents` の要素 `CommonTangent` は次のメンバを持つ。

- `a`, `b`: 第 1 円、第 2 円での接点。
- `normal`: 第 1 円の中心から接点に向く単位法線。
- `inner`: 内公接線なら true。

接点が一致する接線の場合も法線から方向 `rotate90(t.normal)` が分かる。
同一円の共通接線は無数なので空 vector を返す。

## 精度

- 整数座標・半径の位置関係、交点数・接線数は符号付き・符号なしとも全 64 bit 値域で厳密。
  2 円の判定は最大 130 bit の二乗を比較する。
  円と直線の判定は 129 bit の外積の二乗と半径二乗×直線方向の長さ二乗を
  固定長の整数で比較する（外部多倍長整数ライブラリ不要）。
- 実数座標の判定は EPS なし。有限値と安全な途中計算が前提。
- 交点・接点・法線は `Point<long double>`、面積・円周長は `long double`。
  整数でも出力座標は丸め誤差を伴う。接線付近では区別される 2 点が
  丸めによって同じ座標を持つ可能性がある。実数型のほぼ接する円・直線の判定も
  丸め誤差に注意すること。

## 共通部分の面積

`#include "geometry/circle-intersection-area.hpp"`

```cpp
Circle<> a{{0, 0}, 2}, b{{2, 0}, 2};
auto lens = intersection_area(a, b);
std::vector<Point<>> p{{0, -3}, {3, -3}, {3, 3}, {0, 3}};
auto half = intersection_area(a, p); // 2*pi
```

| 関数 | 計算量 | 補助空間 |
| --- | --- | --- |
| `intersection_area(a,b)` (2 円板) | O(1) | O(1) |
| `intersection_area(c,p)` (円板と多角形) | O(N) | O(1) |

多角形は `vector<Point<T>>` または `vector<pair<T,T>>`。
`intersection_area(p,c)` でも同じ面積を取得できる。
円と他方の入力の座標型は同じとする。

- 円同士では、離れているか外接していれば 0、内包・内接なら小さい円の面積。
  部分的に重なる場合は共通弦で区切られた 2 つの弓形の面積を合計する。
- 円と多角形では、各辺を円周との交点で分け、内部区間は三角形、外部区間は
  扇形の符号付き面積を合計する。凸・凹多角形、時計回り・反時計回りを問わない。
  自己交差・穴のない単純多角形を前提とする。3 点未満・半径 0 は面積 0。
- 整数の位置判定と共通弦の平方差は厳密に計算する。
  面積は long double の近似値。小さな角度では Taylor 展開を使い、
  多角形の外に中心がある場合は円内区間の扇形と三角形の差だけを求めて
  桁落ちを抑える。補償和も利用する。極端に薄い重なりや実数のほぼ退化した
  配置では丸め誤差が残る。入力と途中計算が有限であること。

## 最小包含円 (Minimum Enclosing Circle)

`#include "geometry/minimum-enclosing-circle.hpp"`

```cpp
std::vector<Point<>> p{{0, 0}, {2, 0}, {0, 2}};
auto c = minimum_enclosing_circle(p);
if (c) {
  auto center = c->center; // (1,1)
  auto radius = c->r;      // sqrt(2)
}
```

`vector<Point<T>>` と `vector<pair<T,T>>` に対応。空入力は nullopt。
重複点・共線点も扱う。ランダム順序で境界点を更新する増分アルゴリズム。
期待 O(N) 時間（最悪 O(N^3)）、O(N) 補助空間。
任意の乱数シードを第 2 引数で指定でき、デフォルトは再現性のある固定シード。
期待計算量はランダムな順序に対するものであり、固定シードに対する敵対的入力では保証しない。

最小包含円は内部に小さな相対許容誤差を使用する近似計算。
原点を移して計算し、最後に返す中心から各点への最大距離で半径を補正する。
有限値と安全な途中計算が前提。極端な座標やほぼ退化した配置では
中心・半径の丸め誤差が生じ得る。

## Verify

- [AOJ CGL_7_A: Intersection of Circles](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_A)
- [AOJ CGL_7_D: Cross Points of a Circle and a Line](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_D)
- [AOJ CGL_7_E: Cross Points of Circles](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_E)
- [AOJ CGL_7_F: Tangent to a Circle](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_F)
- [AOJ CGL_7_G: Common Tangent](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_G)
- [ABC151 F: Enclose All](https://atcoder.jp/contests/abc151/tasks/abc151_f)
- [AOJ CGL_7_H: Intersection of a Circle and a Polygon](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_H)
- [AOJ CGL_7_I: Area of Intersection between Two Circles](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_I)
