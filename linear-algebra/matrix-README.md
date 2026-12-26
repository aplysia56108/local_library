# Matrix

```cpp
Matrix<long long> a({{1, 1}, {1, 0}});
auto b = a.pow(10);
auto v = b.apply({1, 0});
```

- 正方行列を 0 で初期化する `Matrix<T>(n)` と二次元配列からの初期化。
- `identity(n)`、`operator*`、`pow(k)`（k>=0）、`apply(v)`（列ベクトル）。
- `m[i][j]` で要素を参照・更新できる（行サイズは変更しない）。
- 通常の数値・modint を利用可能。独自半環は `Matrix<T, Ops>` として静的 `zero(), one(), add(a,b), mul(a,b)` を持つ型を指定する。
- 積 O(N³)、累乗 O(N³ log(k+2))、列ベクトルへの作用 O(N²)。行列の空間 O(N²)。
- 算術結果が T で表現可能であること。

検証例: [ABC009 D (XOR/AND 半環)](verify/abc009-d.cpp)。
