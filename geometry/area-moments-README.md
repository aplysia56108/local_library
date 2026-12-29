# 面積・重心の合成 (Area Moments)

`#include "geometry/area-moments.hpp"`

一様な密度の図形の面積と重心から、合成やくり抜き後の面積・重心を求める。
重心を直接加算するのではなく、符号付き面積 A、一次モーメント M = A*G を加算する。
したがって加算はモノイドであり、減算・逆元もある可換群として扱える。
重なった図形は二重に数えるので、幾何学的な和集合の面積が必要なら共通部分を別に差し引く。

## 面積と重心から合成

```cpp
using M = AreaMoments<>;
auto body = M::from_area_centroid(16, {2, 2});
auto hole = M::from_area_centroid(4, {1, 1});
auto rest = body - hole;

auto a = rest.area();             // 12
auto g = rest.centroid().value(); // (7/3, 7/3)
```

`AreaMoments<T>` は `area2 = 2*A`、`moment_x6 = 6*A*G.x`、
`moment_y6 = 6*A*G.y` の3成分を保持する。
`+` / `-` / `+=` / `-=` / 単項 `-` は成分ごとの加減算。
デフォルト構築は単位元（すべてゼロ）。面積がゼロでも一次モーメントは保持され、
`centroid()` はゼロ面積に対して nullopt を返す。面積が負でも符号は保持する。

- 浮動小数点版（デフォルト long double）では `from_area_centroid` が利用できる。
- `ExactAreaMoments = AreaMoments<__int128>` は整数格子多角形のための厳密版。
  面積2倍・一次モーメント6倍が整数であるため、除算なしで累積できる。
  `as_real()` で実数版に変換し、円などの実数面積との合成も可能。
- `AreaMomentsMonoid<T>` は既存モノイドと同じ `value_type / op / e` を提供する。
  `inverse(a)`、`subtract_prefix(l,r)`（r-l）も利用可能。
  浮動小数点では丸め誤差があるため数学的な結合則は厳密には成立しない。

各操作 O(1) 時間・補助空間。

## 多角形・三角形から構築

```cpp
std::vector<Point<>> p{{0, 0}, {4, 0}, {4, 4}, {0, 4}};
auto m = polygon_moments(p); // ExactAreaMoments（整数座標の場合）
auto g = polygon_centroid(p).value(); // (2,2)
```

| 関数 | 意味 | 時間 |
| --- | --- | --- |
| `M::from_triangle(a,b,c)` | 向き付き三角形の寄与 | O(1) |
| `M::from_edge(a,b)` | 三角形 (原点,a,b) の寄与 | O(1) |
| `polygon_signed_moments(p)` | 頂点順による符号付きモーメント | O(N) |
| `polygon_moments(p)` | 頂点順に依らず非負面積に正規化 | O(N) |
| `polygon_centroid(p)` | 重心、ゼロ面積なら nullopt | O(N) |

多角形は `vector<Point<T>>` / `vector<pair<T,T>>` の巡回順。
時計回り・反時計回り、単純な凹多角形にも対応。3 点未満はゼロ。
整数座標では自動で ExactAreaMoments、実数座標では AreaMoments<> を返す。
補助空間は O(1)。

整数版は外積の各積が128bitを超えても先に差を取る。
ただし各三角形や辺の寄与、途中累積・加減算結果の各成分が符号付き128bitに
収まることを要求し、超過時は abort（符号付き整数の未定義動作を避ける）。
座標全64bitで常に面積・一次モーメントが収まるわけではない。
実数版では入力・途中計算が有限であることを要求する。面積や重心の出力は long double。

## 部分多角形の重心: ABC472 F

各辺 a -> b の寄与は、原点との符号付き三角形について

- S = cross(a,b)
- X = S*(a.x+b.x)
- Y = S*(a.y+b.y)

であり、多角形を囲む全辺の和が AreaMoments の3成分になる。
重心は (X/(3*S), Y/(3*S))。循環する辺列の累積和と、閉じる辺 v -> u の
寄与を足せば、反時計回り凸多角形の u -> v の右側を求められる。

```cpp
std::vector<ExactAreaMoments> pref(n + 1);
for (long long i = 0; i < n; ++i) {
  pref[i + 1] = pref[i] +
      ExactAreaMoments::from_edge(p[i], p[(i + 1) % n]);
}
// u, v は 0-indexed
auto m = u < v ? pref[v] - pref[u]
               : pref[n] - pref[u] + pref[v];
m += ExactAreaMoments::from_edge(p[v], p[u]);
auto g = m.centroid().value();
```

前処理 O(N)、クエリ O(1)、累積配列 O(N) 空間。
面積がゼロでなければ、整数の全累積と差分を厳密に計算した後に初めて重心を除算する。
ABC472 F の入力範囲では128bitに余裕を持って収まる。

## Verify

- [ABC472 F: Centroid of a Slice](https://atcoder.jp/contests/abc472/tasks/abc472_f)
