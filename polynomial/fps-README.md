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
任意mod・dynamic_modint向けには畳み込みバックエンドを明示的に指定する。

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


## 畳み込みバックエンドの指定

`FPS<Mint, Convolution>` の第2テンプレート引数には係数列2つから
全畳み込みを返す関数を指定できる。既定は `fps_ntt_convolution<Mint>`
（従来通りACL NTT）。短い入力はFPS側で直接計算する。

任意mod畳み込み（別のヘッダー）を使う例:

```cpp
#include "polynomial/convolution-any-mod.hpp"
#include "polynomial/formal-power-series.hpp"
using mint = atcoder::modint1000000007;
using F = FPS<mint, convolution_any_mod<mint>>;
F f{1, 2, 3};
auto g = f.inv(1000);
```

FPSのfield演算は引き続き素数modが必要。
dynamic_modint も差し替え関数を指定すれば使える（値の生存中にmodを変更しない）。
多点評価・補間・Taylor Shiftにも同じバックエンドを利用できる。

## 合成・合成逆元・多項式 GCD

`polynomial/polynomial-advanced.hpp`:

- `fps_compose(f,g,n)`: f(g(x)) mod x^n（g[0]=0）。
- `fps_revert(f,n)`: f(g(x))=x mod x^n となる g（f[0]=0、f[1]!=0）。
- `polynomial_gcd(a,b)`: モニックな最大公約多項式。
- `polynomial_extgcd(a,b)`: (g,s,t)、g=s*a+t*b。
- `polynomial_inv_mod(a,m)`: 逆元（optional）。

合成は小規模・有効次数が小さい場合には baby-step giant-step を用い、
大規模では二変数 Bostan-Mori による power projection の転置を利用する。
標準 ACL NTT では巡回畳み込みによる middle product も利用。
高速経路は O(M(n) log(n+2)) 時間、O(n log(n+2)) 空間。
標準 ACL の変換長上限を超える場合は従来経路に戻すが、その経路にも
畳み込みの変換長制約がある。独自畳み込みポリシーではその制約に従う。
合成逆元は Newton 法で、補正に必要な導関数の合成・逆元を半分の精度に制限。
高速経路で O(M(n) log(n+2)) 時間、O(n log(n+2)) 空間（合成と同じ）。

多項式 GCD・拡張 GCD・mod m の逆元は、大規模では half-GCD の変換行列を利用。
O(M(N) log(N+2)) 時間、O(N) 空間。小規模と短い商には直接 Euclid 除算を使う。
既存 API は変更なし。素数 mod を前提とする。

比較用: `polynomial/benchmark/polynomial-fast-benchmark.cpp`。
同一ビルド・乱数入力・交互順・全結果一致を確認して中央値を出力する。

```sh
g++ -std=c++23 -O3 -DNDEBUG -I. -I/path/to/ac-library \
  polynomial/benchmark/polynomial-fast-benchmark.cpp -o polynomial-bench
./polynomial-bench 3 16384
```

#114 の FPS 本体、GCC 14.2、共有 AMD EPYC 実行環境での参考値（ms）:

| N | 合成 旧→新 | 合成逆元 旧→新 | GCD 旧→新 |
|---:|---:|---:|---:|
| 2048 | 31.365→12.433 | 81.036→39.281 | 21.059→10.874 |
| 4096 | 105.963→29.049 | 276.224→84.771 | 60.478→23.234 |
| 8192 | 308.625→64.553 | 823.842→151.341 | 294.795→66.164 |
| 16384 | 900.013→147.712 | 2659.958→353.322 | 1195.903→177.388 |

標準 ACL NTT の middle product は ACL 内部 API に依存する。
任意mod用畳み込みなどのカスタムポリシーでは通常の畳み込みを利用する。

## 等間隔の評価点

`polynomial/equispaced.hpp`:

- `lagrange_evaluate(ys,x)`: ys[i]=f(i) から f(x) を O(N) で計算。
- `shift_sample_points(ys,c,m)`: f(c),...,f(c+m-1) を O(M(N+m)) で計算。

元の点に重なる場合や mod をまたぐ場合も対応。N<=mod。
任意modでは `shift_sample_points<Mint, Convolution>(...)` と指定できる。

## 組合せ数

`polynomial/combinatorial-numbers.hpp`:

- `stirling_first<Mint>(n, signed_values=false)`: 第1種の一行。
- `stirling_second<Mint>(n)`: 第2種の一行。
- `bell_numbers<Mint>(n)`: 0 から n までの Bell 数。
- `bernoulli_numbers<Mint>(n)`: 0 から n までの Bernoulli 数（B1=-1/2）。

いずれも n+1 個の係数。Bernoulli は n+1<mod、他は n<mod。
畳み込みポリシーは第2テンプレート引数で指定可能。

## 標準 NTT の inv / exp 高速化

標準の `fps_ntt_convolution<Mint>`（ACL static_modint）を指定した場合のみ、
十分大きい精度で ACL の `internal::butterfly` / `butterfly_inv` を
直接使う。変換長を 2k に抑え、巡回畳み込みのうち折り返しのない高次側を使う。
inv は逆元の変換結果を再利用し、exp は exp(f) とその逆元を同時に精度倍増する。
時間 O(M(n))、空間 O(n) は従来と同じ。
小規模では従来の汎用計算、末尾の少数係数では直接漸化式を使う。
必要な変換長を満たさない場合は汎用経路の制約に従う。
ACL の内部 API に依存するため ACL 更新時にはテストが必要。

独自畳み込みポリシーや任意mod・dynamic_modint の経路は従来通り。
以下のように ACL 畳み込みをラップすれば従来の汎用版と比較できる。

```cpp
template<class M>
inline std::vector<M> generic_convolution(std::vector<M> a, std::vector<M> b) {
  return atcoder::convolution(std::move(a),std::move(b));
}
using Generic = FPS<mint, generic_convolution<mint>>;
using Fast = FPS<mint>;
```

手元比較用プログラム: `polynomial/benchmark/fps-ntt-benchmark.cpp`。
同じバイナリで同じ固定乱数入力について順序を交互に計測し、中央値を比較。
各回の出力一致も検査する。例（ACL のパスは環境に合わせる）:

```sh
g++ -std=c++23 -O3 -DNDEBUG -I. -I/path/to/ac-library \
  polynomial/benchmark/fps-ntt-benchmark.cpp -o fps-bench
./fps-bench 9 262144
```

参考値（共有実行環境、AMD EPYC 9V74、GCC 14.2、9回中央値、ms）:

| N | inv 汎用 | inv 専用 | exp 汎用 | exp 専用 |
|---:|---:|---:|---:|---:|
| 1024 | 0.177 | 0.093 | 0.526 | 0.196 |
| 16384 | 5.310 | 3.386 | 16.319 | 5.088 |
| 65536 | 23.487 | 12.733 | 76.662 | 25.620 |
| 200000 | 105.767 | 57.597 | 352.232 | 110.010 |
| 262144 | 118.323 | 66.027 | 293.252 | 106.703 |

短い入力（入力8、出力65536）の inv は専用経路に入らない。
測定時の負荷変動があるため、個々の倍率は参考値。
