# 任意 mod 畳み込み

```cpp
using mint = atcoder::modint1000000007;
std::vector<mint> a{1,2,3}, b{4,5};
auto c = convolution_any_mod(a,b); // {4,13,22,15}
```

ACL static_modint / dynamic_modint に対応し、mod は合成数でもよい。
短い列は直接積、それ以外は3種類のNTTとCRTで整数係数を復元して mod で剰余を取る。
NTT使用時の最大結果長は 2^24。ACL modint の mod の範囲なら
この結果長の制約からCRTの積が係数上界を超える。
空列との積は空。O((N+M)log(N+M+2)) 時間・O(N+M) 空間。

既存の ACL 畳み込みや FPS の既定の演算経路は変更しない。
検証例: LC Convolution (mod 1000000007)。
