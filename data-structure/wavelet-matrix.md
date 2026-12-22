# WaveletMatrix

静的な `std::vector<long long>` に対し、位置の区間内での値の頻度・順位・大小比較を処理する。
値は `LLONG_MIN` から `LLONG_MAX` まで対応し、負数・重複・空配列も使用できる。

```cpp
#include "data-structure/wavelet-matrix.hpp"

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

## 検証とベンチマーク

- `test/wavelet-matrix-test.cpp`: 空列、全要素同値、負数、重複、64bit 境界、
  64要素単位のワード境界、固定seedの参照比較、int マクロおよび const クエリ。
- `verify/wavelet-matrix/`: Library Checker の Range Kth Smallest、
  Static Range Frequency、および ABC489 E (Two Santas) の提出用コード。
- `benchmark/wavelet-matrix/`: 10万要素・10万クエリ、
  狭い値域と64bit全域の構築・access・kth・freq の計8ケース。

元実装: [eez CP Library](https://28q.github.io/eezCPLibrary/ds/)。
