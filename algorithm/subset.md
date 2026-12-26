# 部分集合列挙・ゼータ / メビウス変換

```cpp
#include "algorithm/subset.hpp"

for_each_submask(0b1011, [](unsigned long long s) {
  // 0b1011, 0b1010, 0b1001, ..., 0
});

std::vector<long long> a{1, 2, 3, 4};
subset_zeta(a);   // {1,3,4,10}
subset_mobius(a); // 元に戻る
```

- `for_each_submask(mask,f,include_empty=true)`: mask の部分集合を数値降順に列挙。既定では空集合も含む。
- `subset_zeta(a)`: 各 mask の部分集合方向の総和へ置換。
- `superset_zeta(a)`: 上位集合方向の総和へ置換。
- `subset_mobius(a)`、`superset_mobius(a)`: 各ゼータ変換の逆変換。
- `or_convolution(a,b)`、`and_convolution(a,b)`: ビット OR / AND 畳み込み。
- 変換の配列長 N は正の2冪（0ビットなら1要素）。変換 O(N log N) 時間・O(1) 追加空間、畳み込み O(N log N) 時間・O(N) 空間。算術型・modint 対応。

検証例: [LC Bitwise OR Convolution](verify/lc-bitwise-or-convolution.cpp)。
