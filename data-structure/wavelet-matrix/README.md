# WaveletMatrix

静的な `std::vector<long long>` に対し、位置の区間内での値の頻度・順位・大小比較を処理する。
値は `LLONG_MIN` から `LLONG_MAX` まで対応し、負数・重複・空配列も使用できる。

```cpp
#include "data-structure/wavelet-matrix/wavelet-matrix.hpp"

const WaveletMatrix wm({3, -1, 4, -1, 5});
wm.kth(0, 5, 1);           // -1
wm.freq(0, 5, -1, 4);      // 3
wm.count(1, 4, -1);        // 2
wm.greater_equal(0, 5, 4); // 2
```

## API

添字・順位は 0-indexed、位置の区間は半開区間 `[l,r)`。
すべてのクエリは const。空区間では個数を求めるクエリは 0 を返す。
順位・最小/最大値を求めるクエリには空でない区間が必要。
範囲外の添字や順位は事前条件違反（assert）。

| API | 意味 |
| --- | --- |
| size(), empty() | 要素数、空判定 |
| operator[](i) | i 番目の要素 |
| kth(l,r,k), kth_largest(l,r,k) | 小さい方 / 大きい方から k 番目 |
| min(l,r), max(l,r) | 最小値 / 最大値 |
| count(l,r,x) | x と等しい要素数 |
| less(l,r,x), less_equal(l,r,x) | x 未満 / 以下の要素数 |
| greater(l,r,x), greater_equal(l,r,x) | x より大きい / 以上の要素数 |
| freq(l,r,x,y) | x 以上 y 未満の要素数。x >= y なら 0 |

## 計算量と実装

N を要素数、B を最小値から最大値までの差のビット幅とする。
B は 0〜64（空列または全要素同値なら 0）。座標圧縮ではなく
符号なし整数で最小値との差を求めてビット幅を決定する。
64bit ワードと累積 popcount によって rank を O(1) で計算する。

- 構築: O(N(B+1)) 時間、O(N) ワードの一時メモリ
- 保持メモリ: O((N/64+1)B+1) ワード
- クエリ: O(B+1) 時間、size/empty は O(1)
- 値域外しきい値の less/count は O(1)

累積 popcount は long long で保持するため、32bit の要素数制限を設けていない。
整数の値域の端でも less_equal / greater は安全に動作する。
freq は右端の値を含まないため、LLONG_MAX を含む上側範囲には greater_equal などを用いる。

## 座標圧縮版 (CompressedWaveletMatrix)

```cpp
#include "data-structure/wavelet-matrix/compressed-wavelet-matrix.hpp"

const CompressedWaveletMatrix wm({100, -50, 1000000000000000000LL, 100, 500});
wm.kth(0, 5, 1);        // 100
wm.less(0, 5, 300);     // 3（300 は元の数列になくてもよい）
wm.count(0, 5, 300);    // 0
wm[2];                  // 1000000000000000000
```

公開 API は通常版と同一で、入力・返り値には圧縮前の値を使う。
内部では昇順の重複なし対応表を構築し、各値の順位を WaveletMatrix に格納する。
異なる値の個数 K に対して B = ceil(log2(K))（K <= 1 なら 0）階層だけ必要になる。
値域が広い場合や重複の多い列に有利。

- 構築: O(N log(N+2)) 時間、O(N) ワードの一時メモリ
- 保持メモリ: O(K + (N/64+1)B+1) ワード（対応表を含む）
- クエリ: O(log(K+2)) 時間、size/empty は O(1)
- 値のしきい値検索では lower_bound/upper_bound で圧縮位置を得る。
  未登録の値・値域外・LLONG_MIN/LLONG_MAX も使用でき、x+1 は計算しない。

kth / access は対応表による O(1) の復元だけでよいが、頻度検索には二分探索が加わる。
元の値域が小さい場合、通常版の方が構築・頻度検索・メモリで有利な場合がある。

## 検証とベンチマーク

- `test/wavelet-matrix-test.cpp`: 空列、全要素同値、負数、重複、64bit 境界、
  64要素単位のワード境界、固定seedの参照比較、int マクロおよび const クエリ。
  両実装に同じテストを適用する。
- `verify/`: Library Checker の Range Kth Smallest、
  Static Range Frequency（通常版・圧縮版）、および ABC489 E (Two Santas) の提出用コード。
- `benchmark/wavelet-matrix/`: 10万要素・10万クエリ、
  狭い値域と64bit全域の構築・access・kth・freq の計16ケース（各実装8ケース）。

元実装: [eez CP Library](https://28q.github.io/eezCPLibrary/ds/)。
