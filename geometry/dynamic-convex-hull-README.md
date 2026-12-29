# 動的凸包 (Dynamic Convex Hull)

`#include "geometry/dynamic-convex-hull.hpp"`

点が任意の順番で追加される点集合の凸包をオンラインで管理する。
挿入専用で、凸包から外れた点を保持しない。

## 使用例

```cpp
DynamicConvexHull<> h;
h.insert({0, 0});
h.insert({4, 0});
h.insert({0, 4});

auto loc = h.point_location({1, 1}); // PointLocation::Inside
bool b = h.contains({2, 2});          // true （境界）
bool v = h.is_vertex({2, 2});         // false （辺上の中間点）
auto a2 = h.area2();                  // 16 （__int128）

h.insert({4, 4});
auto a = h.area();                    // 16.0L
auto p = h.hull();                    // {(0,0),(4,0),(4,4),(0,4)}
```

初期化は空集合から、または点集合を指定して行う。

```cpp
std::vector<Point<>> points{{1, 1}, {2, 2}, {0, 0}};
DynamicConvexHull<> h(points);          // 両端点のみ
DynamicConvexHull<long double> real;    // 浮動小数点座標
```

`std::pair<T,T>` の点も挿入・内外判定・頂点判定・初期化に利用できる。
`hull()` は常に `std::vector<Point<T>>` を返す。

## API

| API | 意味 | 時間 |
| --- | --- | --- |
| `insert(p)` | 点を追加。凸包が変われば true | 償却 O(log(H+2)) |
| `point_location(p)` | Inside / Boundary / Outside | O(log(H+2)) |
| `contains(p)` | 閉凸包に点が含まれるか | O(log(H+2)) |
| `is_vertex(p)` | 凸包の頂点か（共線中間点は除く） | O(log(H+2)) |
| `size()` | 凸包の頂点数 | O(1) |
| `empty()` | 空集合か | O(1) |
| `area2()` | 面積の 2 倍 | O(1) |
| `area()` | 面積（long double） | O(1) |
| `hull()` | 全頂点を辞書順最小点から反時計回りに取得 | O(H) |
| `lower_hull()` / `upper_hull()` | 下側・上側の鎖を辞書順で const 参照 | O(1) |
| `clear()` | 全点を除去 | O(H) |

H は現在の凸包の頂点数。空間 O(H)。N 点からの初期化は O(N log(N+2)) 時間。
1 回の挿入で多数の頂点が除去されることがあるが、除去された点は
挿入専用の操作では再び凸包の頂点にならないので、全体での除去数は O(N)。
鎖は `std::set` を用いて管理する。挿入によって鎖から除去された頂点の
イテレータは無効になる。上下の鎖は両端点を共有する。

## 仕様と精度

- 座標型は 64 bit 以下の整数型または浮動小数点型。入力順・重複の有無は問わない。
- 空集合、1 点、線分、全点共線の状態に対応。全点共線なら両端点のみを管理する。
  点・線分の場合はその上のみ Boundary。
- 凸包の内部や辺上の中間点は保持しない。挿入は集合としての凸包を
  変化させたときのみ true を返す。頂点の削除・挿入した点の総数の取得には対応しない。
- 整数座標での向き・内外判定は全値域で厳密。面積の更新では
  増えた三角形の外積を拡張して加算する。計算される面積は内部で厳密で、
  `area2()` は符号付き `__int128` に収まらなければ `std::abort()` する。
  `area()` はその制約なしに long double へ変換する。
- 浮動小数点座標では有限値と安全な途中計算を要求する。
  EPS は使わず、ほぼ共線・近接境界では丸めによる誤判定があり得る。
  面積は増分を累積するため、取得値には丸め誤差がある。
- コピー・ムーブに対応し、ムーブ元は空になる。

## アルゴリズム

左右の端点を結ぶ下側・上側の鎖をそれぞれ辞書順の平衡二分探索木で持つ。
新しい点の挿入位置を探索し、鎖の外部にある場合だけ追加する。
隣接する 3 点の向きを調べて、凸包から外れた頂点を連続して除去する。

面積は挿入位置の辺を分割した三角形と、鎖の頂点を除去する際の
三角形の非負の面積を加算して維持する。原点基準の巨大な外積の差を
浮動小数点で計算しない。面積の再計算や全頂点の走査は不要。

## Verify

- [Codeforces 70D - Professor's task](https://codeforces.com/problemset/problem/70/D)
