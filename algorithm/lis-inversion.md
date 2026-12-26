# LIS と転倒数

```cpp
#include "algorithm/lis.hpp"
#include "algorithm/inversion-count.hpp"

std::vector<long long> a{3, 1, 2, 2, 5};
auto s = lis(a);        // 狭義: 長さ3
auto t = lis(a, false); // 広義: 長さ4
auto c = inversion_count(a); // 3
```

- `lis(a, strict=true, comp=std::less<T>{})`: `LISResult` を返す。
- `length()`: 最長部分列の長さ、`ending_length[i]`: 添字 i で終わる長さ、`indices`: 復元された元の添字列（0-indexed）。
- `strict=false` なら同値可。比較関数も指定可能。
- `inversion_count(a)`: i<j かつ a[i]>a[j] の組数。同値を除く。座標圧縮後 ACL Fenwick Tree で数える。
- 空列を扱える。計算量はいずれも O(N log(N+2)) 時間、O(N) 空間。

検証例: [LC LIS](verify/lc-longest-increasing-subsequence.cpp)、[ABC261 F](verify/abc261-f.cpp)。
