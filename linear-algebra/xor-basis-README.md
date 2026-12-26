# XOR 基底

```cpp
XorBasis<> b;
b.insert(3);
b.insert(5);
b.insert(6);     // false (3 xor 5)
b.rank();        // 2
b.contains(6);   // true
b.max_xor();     // 6
b.min_xor(7);    // 1
```

- `XorBasis<U=unsigned long long, Bits=digits(U)>` は符号なし整数の GF(2) 基底。
- `insert`, `contains`, `min_xor(x)`, `max_xor(x)` は O(Bits)。`rank` は O(1)。
- `min_xor`, `max_xor` は x と基底で表せる任意の値との XOR を最小化・最大化する。
- `reduced_basis()` は O(Bits²) で掃き出し済みのベクトル列を返す。これを一度計算すると k の各ビットから昇順 k 番目を O(Bits) で求められる。
- 添字付き区間 XOR 基底は対象外。__uint128_t も利用可能。

検証例: [ABC283 G](verify/abc283-g.cpp)。
