# 三角形 (Triangle)

`#include "geometry/triangle.hpp"`

3 頂点を `Point<T>` で与える。座標型は 64 bit 以下の整数または実数。
時計回り・反時計回りのどちらでも利用できる。

```cpp
Point<> a{0, 0}, b{4, 0}, c{0, 3};
auto o = circumcenter(a, b, c).value(); // (2, 1.5)
auto i = incenter(a, b, c).value();     // (1, 1)
auto h = orthocenter(a, b, c).value();  // (0, 0)
auto g = triangle_centroid(a, b, c);   // (4/3, 1)

auto outer = circumcircle(a, b, c).value(); // center=(2,1.5), r=2.5
auto inner = incircle(a, b, c).value();     // center=(1,1), r=1
```

| 関数 | 戻り値・意味 |
| --- | --- |
| `triangle_area(a,b,c)` | 面積（非負） |
| `triangle_perimeter(a,b,c)` | 周長 |
| `triangle_angle_type(a,b,c)` | 鋭角・直角・鈍角・退化 |
| `triangle_centroid(a,b,c)` | 重心 |
| `circumcenter(a,b,c)` | 外心 |
| `incenter(a,b,c)` | 内心 |
| `orthocenter(a,b,c)` | 垂心 |
| `circumcircle(a,b,c)` | 外接円 |
| `incircle(a,b,c)` | 内接円 |

いずれも O(1) 時間・O(1) 補助空間。

- `TriangleAngleType` は Degenerate, Acute, Right, Obtuse の 4 種類。
- 外心・内心・垂心は `optional<Point<long double>>`、
  外接円・内接円は `optional<Circle<long double>>` を返す。
  3 点が共線または重複する場合は nullopt。
- 面積・周長は long double、重心は Point<long double>。
  共線・重複点の重心は座標の算術平均として定義する。
- 外接円は 3 点を通る円。鈍角三角形では最小包含円と異なる。

## 精度・実装

外心は u=b-a, v=c-a として、a を原点とした座標を
u/2 + rotate90(u) * dot(v,c-b)/(2*cross(u,v)) と求める。
垂心は同じ係数を利用する。内心は対辺長を重みとする加重平均、内接円半径は 2*面積/周長。

整数では座標の差を 128 bit に拡張し、内積・外積は各積の差を厳密に計算してから実数へ変換する。
共線・角の分類は64bit座標の全値域で厳密。整数の重心は座標の和を128bitで計算する。
出力座標・半径・面積・周長は丸め誤差を伴う。

実数は EPS を使用しない。外心・内心等の計算では必要に応じて
2 の冪でスケーリングし、積の overflow/underflow を抑える。
入力と出力、およびそれ以外の途中計算は有限であることを要求する。
極端に細長い・ほぼ共線の三角形、極端に異なるスケールの値では精度低下や退化判定の誤差があり得る。
返された円について、丸め後の座標での厳密な接触は保証しない。

最小包含円の 3 点からの外接円構築もこの実装を共用する。
最小包含円では境界点を覆うように、丸め後の中心からの距離で半径を補正する。

## Verify

- [AOJ CGL_7_B: Incircle of a Triangle](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_B)
- [AOJ CGL_7_C: Circumscribed Circle of a Triangle](https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_C)
