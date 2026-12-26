# FormalPowerSeries / FPS

```cpp
#include "polynomial/formal-power-series.hpp"

using mint = atcoder::modint998244353;
FPS<mint> f{1, -1};
auto g = f.inv(6);          // 1+x+x²+...+x⁵
auto h = FPS<mint>{0,1}.exp(6);
auto p = f.pow(100, 6);
auto root = p.sqrt(6);       // optional<FPS<mint>>
```

係数は定数項から昇順に保持する。std::vector<mint> と同様の添字、
resize、push_back、イテレータなどが使える。ACL の static_modint を指定し、
既定値は modint998244353。既存のテンプレート同様、ACLは int マクロより先に include する。

| API | 内容 |
| --- | --- |
| `pre(n)` | x^n 以上を除き、ちょうど n 係数に0埋め |
| `trim()` | 多項式として上位0を除く（零多項式は空列） |
| `shift_left(k), shift_right(k)` | x^k 倍 / 下位 k 係数を除く |
| `+, -, *, +=, -=, *=` | 多項式・スカラー演算 |
| `mul_trunc(g,n)` | fg mod x^n |
| `diff(), integral()` | 微分・積分（積分定数0） |
| `inv(n)` | 逆元。f[0] != 0 |
| `log(n)` | 対数。f[0] == 1 |
| `exp(n)` | 指数。f[0] == 0 |
| `pow(k,n)` | 非負整数 k 乗。先頭0やk=0に対応 |
| `sqrt(n)` | 平方根。奇素数 mod、解なしは nullopt |
| `divmod(g), /, %` | 多項式の商・余り（g は零多項式でない） |
| `eval(x)` | Horner法 |

FPS の精度指定 n を省略すると現在の係数数。入力不足分は0として
扱い、FPS演算の結果はちょうど n 係数。通常の多項式の積では
係数数は N+M-1（空列との積は空）、商・余りは trim した形。

## 計算量・制約

M(n) = O(n log(n+2)) を ACL NTT による積の計算量とする。
短い入力は直接計算する。Newton 法（精度倍増）を使い、
inv / log / exp / pow / sqrt は O(M(n)) 時間・O(n) 一時領域。
pow はさらに定数項の累乗 O(log(k+1))、sqrt は既存 mod_sqrt の定数項平方根計算が必要。
divmod は O(M(N+M))。微分・積分・評価は O(N)。
積分に使う逆元の計算は素数 mod を前提に O(N)。

mod は素数、log/exp/pow の精度 n は mod 以下。
NTTを使う演算では各畳み込みの必要な2冪長が mod-1 を割り切る必要がある
（998244353の最大変換長は2^23。FPS内部で精度より長い変換を使用する場合がある）。
任意mod・dynamic_modint向けの高速畳み込みは別機能とする。

sqrt は最初の非零係数の小さい平方根を選び、決まらない上位係数は0とする。
多項式除算と形式的逆元は別操作。

`test/formal-power-series-test.cpp` は乱択した積・指数・逆元・対数・累乗・
平方根・除算を直接計算と比較する。Library Checker 用コードは verify/ に置く。

## 多項式の応用演算

`polynomial/polynomial-tools.hpp`:
- `taylor_shift(f,c)`: f(x+c)。階乗と畳み込みによる O(N log N)。
- `multipoint_evaluation(f,xs)`: 全評価点でのfの値（重複可）。
- `polynomial_interpolation(xs,ys)`: 相異なる点での補間。点数分の係数を返す。
- `PolynomialProductTree<Mint> tree(xs)`: 同一の評価点を再利用する。
  product(), evaluate(f), interpolate(ys) を提供する。
  K点の積木構築・補間は O(K log² K)、評価は次数と点数に応じた O((N+K)log(N+K)+K log² K)。

検証：Taylor Shift、Multipoint Evaluation、Polynomial Interpolation の Library Checker 用コード。
