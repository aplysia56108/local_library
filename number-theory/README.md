# 数論（Number Theory）

| ヘッダー | 内容 |
| --- | --- |
| [prime.hpp](prime.hpp) | 素数判定・素因数分解・約数列挙（Osa-K と Pollard's Rho の自動選択） |
| [osa_k.hpp](osa_k.hpp) | 動的拡張可能な Osa-K 法 |
| [miller_rabin.hpp](miller_rabin.hpp) | 64bit 整数の決定的素数判定 |
| [pollard_rho.hpp](pollard_rho.hpp) | 64bit 整数の素因数分解 |
| [prime_counting.hpp](prime_counting.hpp) | Lehmer 法による素数計数 |
| [discrete-logarithm.hpp](discrete-logarithm.hpp) | 拡張 Baby-step Giant-step による最小非負整数の離散対数 |

## 利用例

```cpp
#include "number-theory/prime.hpp"
#include "number-theory/discrete-logarithm.hpp"

Prime p;
auto factors = p.factorize(120);
auto x = discrete_logarithm(2, 8, 13);  // 3
```

旧 `prime/` のヘッダーはこのディレクトリに移動しました。
離散対数は `utility/all` には含めず、必要に応じて個別にインクルードしてください。
