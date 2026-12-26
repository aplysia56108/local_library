# 全方位木 DP（Rerooting）

`graph/rerooting.hpp` は、双方向の辺で表した木に対して、
すべての頂点を根とした DP 値を線形時間で計算する。

## 使用例：重み付き木の距離和

各頂点から全頂点までの距離の総和を求める。

```cpp
#include "graph/rerooting.hpp"

Graph<> g(3);
g.add_edge(0, 1, 2, true);
g.add_edge(1, 2, 3, true);

using S = std::pair<long long, long long>;  // (頂点数, 距離和)
auto op = [](S a, S b) -> S {
  return {a.first + b.first, a.second + b.second};
};
auto e = []() -> S { return {0, 0}; };

auto add_vertex = [](S x, long long v) -> S {
  return {x.first + 1, x.second};  // 頂点 v 自身を追加（距離0）
};
auto add_edge = [](S x, const edge<>& ed) -> S {
  return {x.first, x.second + x.first * ed.cost};
};

auto dp = rerooting<S, op, e>(g, add_vertex, add_edge);
// dp[0] = {3, 7}, dp[1] = {3, 5}, dp[2] = {3, 8}
```

## 公開 API

```cpp
rerooting<M>(g, add_vertex, add_edge, root = 0);
rerooting<S, Op, E>(g, add_vertex, add_edge, root = 0);
```

- `M` は既存の `common/monoid.hpp` に対応するモノイド型。
  `value_type`、`op(a, b)`、`e()` を持つ。
- `S = M::value_type` は隣接部分木から受け取る DP 値の型。
- `add_vertex(S, long long v) -> R` は、隣接部分木の集約値に
  頂点 `v` 自身の情報を反映する。隣接部分木が空なら単位元を受け取る。
- `add_edge(R, const edge<T>& ed) -> S` は、頂点 `ed.from` を根とする
  DP 値を `ed.to` 側から集約できる値に変換する。
  辺の始点、終点、重み、ID を利用できる。
- 戻り値は `std::vector<R>`。頂点番号 `v` に対する全方位木 DP の結果は
  `dp[v]`。
- `S` と `R` は異なってよい。頂点ごとの重みなどはラムダにキャプチャできる。
  `Op` と `E` は既存の `Monoid<S, Op, E>` と同様に非型テンプレート引数。
- `root` は計算のための仮の根であり、結果には影響しない。

## 計算方法

各辺について、辺を切ったときの両側の部分木 DP を計算する。

1. 仮の根から、親が子より先に現れる探索順を作る。
2. 探索順を逆に辿り、子から親への DP を計算する。
3. 探索順に辿り、各頂点で隣接部分木の累積積を作って、
   親から子への DP を計算する。目的の子から受け取る値だけを除外する。
4. 全隣接部分木の集約値に頂点自身の情報を反映して、頂点番号順に返す。

可換性は不要。結合の順序は常に `g[v]` の隣接リストの順序に従う。
除外対象の辺が途中にある場合も、それ以外の辺の相対順序を維持する。
逆元も不要。

## 前提条件と計算量

- グラフは空、または連結かつ閉路のない木であり、各辺は両方向に存在する。
  `Graph::add_edge(u, v, cost, true)` で構築できる。
  同じ無向辺の両方向で異なるコストやIDを持っていてもよい。
- 空グラフの場合は空配列を返す。森は対象外。
- `add_vertex` と `add_edge` は同一の入力に対し同一の結果を返すこと。
- 再帰は使わないので、長いパス状の木でも再帰スタックを消費しない。
- 値の演算・コピーを O(1) とした場合、時間 O(N)、追加空間 O(N)。
  累積積の作業バッファは各頂点で再利用し、最大次数に比例する。

## テスト・Verify

- [単体テスト](test/rerooting-test.cpp)：空・1頂点・スター木、重み付き距離和、非可換モノイド、方向付き辺情報、仮の根の変更。
- [ABC220 F - Distance Sums 2](verify/abc220-f.cpp)
- [Educational DP Contest V - Subtree](verify/dp-v.cpp)
