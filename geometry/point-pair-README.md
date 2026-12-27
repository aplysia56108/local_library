# 最近点対・最遠点対 (Closest/Farthest Pair)

## 利用例

```cpp
#include "geometry/closest-pair.hpp"
#include "geometry/farthest-pair.hpp"

std::vector<Point<>> p{{0, 0}, {1, 0}, {3, 4}};

auto closest = closest_pair(p).value();     // (0, 1)
auto farthest = farthest_pair(p).value();   // (0, 2)

// 凸包を既に求めている場合は O(H) で直径を与える頂点の組を得る。
auto hull = convex_hull(p);
auto diameter = farthest_pair_on_hull(hull).value();

// 数値が符号付き 128 bit に収まる場合
auto d2 = distance2(p[closest.first], p[closest.second]);
```

| API | 内容 | 時間 | 補助空間 |
| --- | --- | --- | --- |
| `closest_pair(points)` | 元の入力で最も近い点の組 | O(N log N) | O(N) |
| `farthest_pair(points)` | 元の入力で最も遠い点の組 | O(N log N) | O(N) |
| `farthest_pair_on_hull(hull)` | 凸包の直径を与える頂点の組 | O(H) | O(1) |
| `compare_distance2(a,b,c,d)` | 距離の二乗の比較 | O(1) | O(1) |

- `Point<T>` と `std::pair<T,T>` に対応。入力は変更しない。
- 点対を求める関数は `std::optional<std::pair<long long,long long>>` を返す。
  0-indexed の添字 (i,j) は i < j。最適解が複数存在する場合はそのうち 1 組。
  2 点未満なら nullopt。
- 重複座標を持つ点も添字が異なれば別の点として扱う。
  最近点対の距離が 0 の場合や、全点が共線・同一座標の場合にも対応。
- `farthest_pair_on_hull` の添字は凸包内の添字。
  3 点以上の入力では厳密に凸な多角形を反時計回りに並べる必要がある。
  `convex_hull(points)` の結果はそのまま利用できるが、
  辺上の非頂点を残した `convex_hull(points,true)` や始点を末尾に再掲した列は
  この前提を満たさない場合がある。任意の点集合には `farthest_pair` を利用する。

## 精度

`#include "geometry/distance-compare.hpp"`

```cpp
// dist(a,b) < dist(c,d) なら -1、等しいなら 0、遠いなら +1。
auto cmp = compare_distance2(a, b, c, d);
```

符号付き・符号なし 64 bit 以下の整数座標では全値域で厳密。
座標差の二乗は符号なし 128 bit に収まるが、2 軸の和は最大 129 bit 必要なため、
上位 1 bit と下位 128 bit を組にして比較する。
したがって従来の数値を返す `distance2` の値域制約を超えていても、
最近・最遠点対の選択および `compare_distance2` は安全。

浮動小数点座標は有限値を要求し、外積・距離の二乗などの途中計算が
オーバーフロー・アンダーフローしないことが前提。
丸め誤差によりほぼ等しい距離や凸包の向き判定を誤る場合がある。
EPS は使用しない。

## アルゴリズム

### 最近点対

x 座標でソートした後、分割統治法で左右の最近点対を求める。
マージ時に y 座標順を維持し、分割線から現在の最小距離より近い帯領域だけを探索する。
帯内の候補は y 座標差の二乗が最小距離以上になった時点で打ち切る。
平方根を計算せず、距離比較のみで処理する。
同一座標の点は初期ソート後にまとめて検出する。

### 最遠点対

厳密な凸包を構築してから Rotating Calipers で対蹠点を探索する。
平行な支持辺が存在する場合は両端点を候補に含める。
凸包の点数を H とすると凸包構築後の探索は O(H)。
元の入力における 2 添字は選んだ座標を走査して復元する。

## Verify

- [Library Checker: Closest Pair](https://judge.yosupo.jp/problem/closest_pair)
- [Library Checker: Furthest Pair](https://judge.yosupo.jp/problem/furthest_pair)
