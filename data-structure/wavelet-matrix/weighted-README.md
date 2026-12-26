# WeightedWaveletMatrix

```cpp
#include "data-structure/wavelet-matrix/weighted-wavelet-matrix.hpp"

WeightedWaveletMatrix wm({3, 1, 4, 1, 5});
wm.sum_less_equal(0, 5, 3); // 5
wm.sum_smallest(0, 5, 3);   // 5

WeightedWaveletMatrix<long long> w({3, 1, 1}, {10, 20, 30});
w.sum_smallest(0, 3, 1); // 20
w.sum_largest(0, 3, 2);  // 40
```

通常の座標圧縮 Wavelet Matrix API に加えて:

- `sum(l,r)`: 全重み和（O(1)）。
- `sum_less(l,r,x)`, `sum_less_equal(l,r,x)`: 値が x 未満 / 以下の重み和。
- `sum_range(l,r,x,y)`: 値が [x,y) の重み和。
- `sum_smallest(l,r,k)`, `sum_largest(l,r,k)`: 値の小さい / 大きい方 k 個の重み和。k=0 を含む。
- 同値では元の添字の昇順 / 降順で選択する。空区間は和 0。
- 重みを省略すると各値をそのまま重みとする。符号付き重み、__int128 なども使用可能。加減算結果が重み型で表現可能であること。

異なる値の個数 K に対して B=ceil(log2 K)（K<=1 なら0）。
構築 O(N log(N+2))、重み和クエリ O(log(K+2))、累積和の保持領域は (B+1)(N+1) 個の Weight。通常版の rank 情報を共有する実装で、通常版自体のサイズや処理は変えない。

検証例: [ABC339 G](verify/abc339-g.cpp)。
