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

## 処理順序の指定

```cpp
Mo mo(n);                    // Auto（既定）
Mo<MoOrder::Auto> a(n);       // 自動選択
Mo<MoOrder::Snake> s(n);      // 蛇行順
Mo<MoOrder::Hilbert> h(n);    // ヒルベルト順
```

- **Snake**: ブロック幅 B は標準で max(1, floor(N / sqrt(Q))) とする（Q > 0）。
  右端をブロックごとに昇順・降順に切り替え、同じ右端なら左端の昇順に並べる。
- **Hilbert**: (l, r) をヒルベルト曲線上の位置でソートする。
  4段分の処理を定数テーブルにまとめ、座標32ビット以下なら64ビットキー、
  それより大きい場合は128ビットキーを使用する。
- **Auto**: 両方のソート順について、初期区間 [0, 0) からの
  端点移動回数の総和を比較し、少ない方を選ぶ。同値なら Snake。
  回答処理や追加・削除コールバックは選択した順序でのみ実行される。
  2回のソートが必要となるため、端点移動が少なくても総実行時間が
  最小になるとは限らない。

`run` の末尾引数に正のブロック幅を指定できる。
Auto では Snake 候補にのみ適用され、Hilbert 指定時には0でなければならない。

`query_order(block_size = 0)` でコールバックを実行せずに、
選択されたクエリの登録番号の列を取得することもできる。

## 計算量

| 方式 | 順序の構築時間 | 端点移動回数 |
| --- | --- | --- |
| Snake | O(Q log(Q + 1)) | O(QB + N min(Q, N/B + 1)) |
| Hilbert | O(Q log(Q + 1) + Q log(N + 1)) | O(N sqrt(Q) + Q) |
| Auto | O(Q log(Q + 1) + Q log(N + 1)) | 2方式の移動回数の最小値 |

Snake の自動ブロック幅では O(N sqrt(Q) + Q) 回の端点移動となる。
すべての方式で answer は Q 回呼ばれ、追加メモリは O(Q)。

点更新を含むクエリには対応しない。
