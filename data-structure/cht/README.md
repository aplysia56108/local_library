# Dynamic Li Chao Tree

任意順の直線追加・線分追加と整数座標上の点クエリを処理する Convex Hull Trick の一種。
点クエリの座標を事前に列挙・圧縮する必要はない。

```cpp
#include "data-structure/cht/dynamic-li-chao-tree.hpp"

DynamicLiChaoTree<> cht(-100, 101);  // 管理範囲 [-100, 101)
cht.add_line(2, 3);                  // y = 2x + 3
cht.add_segment(-5, 10, -1, 4);     // [-5, 10) のみ y = -x + 4
auto v = cht.query(3);               // std::optional<long long>{1}
```

- `DynamicLiChaoTree<T = long long, Min = true>`。
- 最大値クエリには `DynamicLiChaoTree<long long, false>` を使用する。
- 座標は `long long` で、管理範囲はコンストラクタで指定する半開区間。
- 係数・評価値は `T`。内部でも `T` で評価するので、追加する直線・線分の有効範囲内で `a*x` と `a*x+b` がオーバーフローしないこと。64bit 整数同士の積などには `T = __int128_t` が使える。
- `query(x)` は x で有効な直線・線分が存在しなければ `std::nullopt` を返す。
- 個別削除は非対応。全消去には `clear()` を使用する。

## API

| 操作 | 内容 | 計算量 |
| --- | --- | --- |
| `DynamicLiChaoTree(xmin, xmax)` | 管理範囲 [xmin, xmax) を指定（xmin < xmax） | O(1) |
| `add_line(a, b)` | 全範囲に y = ax+b を追加 | O(L) |
| `add_segment(l, r, a, b)` | [l, r) のみ y = ax+b を追加（空区間は無視） | O(L²) |
| `query(x) const` | 点での最小値／最大値を取得 | O(L) |
| `clear()` | 全直線・線分を削除し容量を維持 | O(使用ノード数) |
| `reserve(n)` | n ノード分の領域を事前確保 | 再確保時 O(使用ノード数) |

W = xmax - xmin（数学的な区間幅）、L = 1 + log W。
区間・クエリ座標は管理範囲内でなければならない。追加の計算量はノード確保について償却。

## 実装

動的なセグメント木の各ノードが高々1本の直線を保持する。
直線追加は区間両端での比較で優劣が確定した場合に終了し、
そうでなければ中央で優れる直線を残して他方を必要な子へ伝播する。
線分追加は対象区間をセグメント木の区間に分解し、各区間に直線を挿入する。

ノードは `std::vector` と 32bit のノード ID で管理する。
直線追加1回につき新規ノードは高々1個、線分追加1回につき O(L) 個で、
点クエリは新しいノードを確保しない。
直線追加回数を N、線分追加回数を M とすると、使用ノード数は O(1 + N + ML)。

## Verify

- [Line Add Get Min](https://judge.yosupo.jp/problem/line_add_get_min)
- [Segment Add Get Min](https://judge.yosupo.jp/problem/segment_add_get_min)
