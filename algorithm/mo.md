# Mo's Algorithm

長さ N の静的な列に対する Q 個の区間クエリをオフラインで処理する。
現在の区間に対し、端点の1要素の追加・削除によって集約値を更新できる場合に利用する。

## 使用例：区間の異なる値の個数

```cpp
#include "algorithm/mo.hpp"

// a の値は [0, m) に座標圧縮済み。
// queries は0-indexedの半開区間 [l, r) の列。
Mo mo(a.size());
for (auto [l, r] : queries) mo.add_query(l, r);

std::vector<long long> cnt(m), ans(queries.size());
long long distinct = 0;
auto add = [&](long long i) {
  if (++cnt[a[i]] == 1) ++distinct;
};
auto erase = [&](long long i) {
  if (--cnt[a[i]] == 0) --distinct;
};
mo.run(add, erase, [&](long long id) {
  ans[id] = distinct;
});
```

## 左右で異なる処理

転倒数など、区間の左端と右端で追加・削除の処理が異なる場合は以下の形式を利用できる。

```cpp
mo.run(add_left, add_right, erase_left, erase_right, answer);
```

各追加・削除コールバックには対象要素の添字が、answer にはクエリの登録番号が渡される。
実行開始時には空区間 [0, 0) に対応する状態を用意すること。
回答順は登録順と異なるため、登録番号を用いて結果を保存する。
実行後は最後に処理した区間の状態が残る。再実行時は外部の状態を初期化する。

## 計算量

ブロック幅 B は標準で max(1, floor(N / sqrt(Q))) とする（Q > 0）。
右端をブロックごとに昇順・降順に切り替える蛇行順で処理する。
各コールバックが O(1) の場合、総時間 O(Q log Q + N sqrt(Q) + Q)、追加メモリ O(Q)。
run の末尾引数に正のブロック幅を指定して調整することもできる。

点更新を含むクエリには対応しない。
