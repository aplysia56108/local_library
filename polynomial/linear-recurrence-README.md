# 線形漸化式・Bostan–Mori

```cpp
using mint = atcoder::modint998244353;
std::vector<mint> a{0,1}, c{1,1};
auto f = linear_recurrence(a,c,1000000000000000000LL);
auto coeff = bostan_mori(std::vector<mint>{0,1},
                         std::vector<mint>{1,-1,-1}, 100);
auto inferred = berlekamp_massey(std::vector<mint>{0,1,1,2,3,5,8,13});
```

- `bostan_mori(p,q,k)`: 有理型FPS P/Q の x^k 係数。q[0] != 0。
- `linear_recurrence(initial,c,k)`: a[n]=c[0]a[n-1]+...+c[d-1]a[n-d]。
  initial と c はともに長さ d。d=0 は全零列。
- `berlekamp_massey(a)`: 有限列に適合する最小次数漸化式の係数を同じ順序で返す。
  十分なサンプルがあれば未知の漸化式を推定できる。全零列は空。

Bostan–Mori と線形漸化式の k 項計算は ACL の NTT を使用し、
次数 d に対して O(d log(d+2) log(k+2)) 時間、O(d) 空間。
Berlekamp–Massey は体上で O(N²) 時間、O(N) 空間。
FPS型には依存せず、ACL modintのvectorで利用できる。
