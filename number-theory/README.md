# 数論（Number Theory）

| ヘッダー | 内容 |
| --- | --- |
| [prime.hpp](prime.hpp) | 素数判定・素因数分解・約数列挙（Osa-K と Pollard's Rho の自動選択） |
| [osa_k.hpp](osa_k.hpp) | 動的拡張可能な Osa-K 法 |
| [miller_rabin.hpp](miller_rabin.hpp) | 64bit 整数の決定的素数判定 |
| [pollard_rho.hpp](pollard_rho.hpp) | 64bit 整数の素因数分解 |
| [prime_counting.hpp](prime_counting.hpp) | Lehmer 法による素数計数 |
| [discrete-logarithm.hpp](discrete-logarithm.hpp) | 拡張 Baby-step Giant-step による最小非負整数の離散対数 |
| [integer-root.hpp](integer-root.hpp) | 正確な整数の k 乗根（128bit まで対応） |
| [enumerate-quotients.hpp](enumerate-quotients.hpp) | 商の列挙・商が一定となる区間の列挙 |
| [arithmetic-functions.hpp](arithmetic-functions.hpp) | Euler のトーシェント関数・ Möbius 関数（個別計算・線形篩） |
| [multiplicative-order.hpp](multiplicative-order.hpp) | 乗法位数・素数を法とした最小の原始根 |
| [mod-sqrt.hpp](mod-sqrt.hpp) | Tonelli-Shanks 法による素数を法とした剰余平方根 |
| [divisor-transform.hpp](divisor-transform.hpp) | 約数・倍数ゼータ変換、逆変換、GCD / LCM Convolution |
| [arbitrary-mod-binomial.hpp](arbitrary-mod-binomial.hpp) | 素数・合成数を法とする二項係数 |

## 利用例

```cpp
#include "number-theory/prime.hpp"
#include "number-theory/discrete-logarithm.hpp"

Prime p;
auto factors = p.factorize(120);
auto x = discrete_logarithm(2, 8, 13);  // 3
```

### 商の区間列挙

```cpp
#include "number-theory/enumerate-quotients.hpp"

// 1 <= i <= 10 で floor(10 / i) が等しい閉区間 [l, r] を列挙。
// [1,1]: 10, [2,2]: 5, [3,3]: 3, [4,5]: 2, [6,10]: 1
for_each_quotient_range(10, [](QuotientRange v) {
  // v.l, v.r, v.q
});
auto quotients = enumerate_quotients(10);  // {1, 2, 3, 5, 10}
```

### 数論関数・剰余演算

```cpp
#include "number-theory/integer-root.hpp"
#include "number-theory/arithmetic-functions.hpp"
#include "number-theory/multiplicative-order.hpp"
#include "number-theory/mod-sqrt.hpp"
#include "number-theory/arbitrary-mod-binomial.hpp"

auto r = kth_root_integer(1000LL, 3);       // 10
auto phi = euler_phi(12);                   // 4
auto mu = mobius(30);                       // -1
auto table = euler_phi_table(10000);        // 添字 1 から 10000 まで
auto order = multiplicative_order(2, 7);   // 3
auto g = primitive_root(998244353);         // 3
auto x = mod_sqrt(4, 7);                    // 2
ArbitraryModBinomial choose(12);
auto c = choose(6, 2);                     // 3
```

- 剰余平方根・原始根は素数を法とする。
- 乗法位数は底と法が互いに素でなければ -1 を返す。
- 約数・倍数変換と GCD / LCM Convolution は 1-indexed（添字 0 は未使用）。LCM Convolution は配列の範囲を超える lcm を求めない。
- 任意法の二項係数は素数冪ごとに前計算する。デフォルトでは素数冪が 10^7 以下のときにテーブルを構築し、それを超える場合は小さい k 向けの直接計算に切り替える。第2引数で前計算上限を変更できる。巨大な法かつ巨大な k には向かない。

旧 `prime/` のヘッダーはこのディレクトリに移動しました。
数論ライブラリは `utility/all` に追加せず、必要に応じて個別にインクルードしてください。
