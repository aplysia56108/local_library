# DynamicWaveletMatrix

[DynamicBitVector](../bit-vector/README.md) を各ビット層に使用し、位置指定の挿入・削除・点更新に対応する Wavelet Matrix。
静的版 `WaveletMatrix` / `CompressedWaveletMatrix` とクエリの名前・添字・順位・区間の意味を揃えている。

## 値域の型と prefix のビット数

```cpp
DynamicWaveletMatrix<> wm;                        // long long 全域、32bit prefix
DynamicWaveletMatrix<long long> wm2;               // 同上
DynamicWaveletMatrix<std::int32_t> wm32;           // 符号付き32bit全域、32bit prefix
DynamicWaveletMatrix<std::uint32_t> u32;           // [0, UINT32_MAX]、32bit prefix
DynamicWaveletMatrix<std::uint64_t> u64;           // [0, UINT64_MAX]、32bit prefix
DynamicWaveletMatrix<__int128_t> i128;             // 符号付き128bit全域
DynamicWaveletMatrix<__uint128_t, 64> u128;        // 符号なし128bit全域、64bit prefix
CompressedDynamicWaveletMatrix<__int128_t> c128;
DynamicWaveletMatrix<std::int32_t, 64> wm64;       // 符号付き32bit全域、64bit prefix
CompressedDynamicWaveletMatrix<long long, 64> c64;
```

第1テンプレート引数は値域を指定する整数型（既定は long long）。
符号付き・符号なしの64bit整数に加え、GCC/Clang の128bit整数型
（`__SIZEOF_INT128__` が定義される環境の `__int128_t` / `__uint128_t`）も指定できる。
通常版の既定値域は指定型の全域で、実行時指定でさらに狭めることもできる。
座標圧縮版では登録可能な値域を指定するが、層数は登録キー数によって決まる。

第2テンプレート引数は各層の内部累積和のビット数（32または64、既定は32）。
32bit prefix版の列長は UINT32_MAX 以下（超過時は std::length_error）。
公開APIの添字・順位・個数はすべて long long。
格納値と検索しきい値の型は公開メンバ型 `value_type` とする。
これまでの型との互換性を維持するため、Value の全値が long long に収まる場合は
long long、それ以外は Value（uint64_t / 符号付き・符号なし128bit）となる。
符号なしの value_type を使う場合、負の値を直接しきい値や更新値として渡さないこと
（C++ の暗黙変換で符号なし値に変換される）。
初期列・universe は異なる整数型の vector も受け付けるが、
実際の値は指定した値域内に収めること（変換前に assert で検査する）。

変数宣言では型推論により `DynamicWaveletMatrix wm(a);` と書ける。
この場合の値域型は入力 vector の要素型によらず既定の long long。
64bit符号なしや128bitの全域を使う場合は Value を明示する。
型名として利用する際は `DynamicWaveletMatrix<>` / `CompressedDynamicWaveletMatrix<>` と書く。

## 通常版

```cpp
#include "data-structure/wavelet-matrix/dynamic-wavelet-matrix.hpp"

DynamicWaveletMatrix wm({3, -1, 4, -1, 5}, -100, 100);
wm.kth(0, 5, 1);       // -1
wm.freq(0, 5, -1, 4);  // 3

wm.insert(2, 10);      // {3,-1,10,4,-1,5}
auto old = wm.set(0, -3); // 3
auto removed = wm.erase(2); // 10
wm.push_back(100);
wm.pop_back();         // 100
```

### 値域の指定

```cpp
DynamicWaveletMatrix full;          // 空列、long long 全域
DynamicWaveletMatrix full2(a);       // 初期列あり、long long 全域
DynamicWaveletMatrix narrow(-10, 10); // 空列、値域 [-10,10]
DynamicWaveletMatrix narrow2(a, -10, 10);
```

静的版とは異なり、初期列以外の値も後から挿入されるため、初期列だけから値域を推定しない。
デフォルトは第1テンプレート引数で指定した整数型の全域（省略時は符号付き64bit全域）。
値域 `[lo,hi]` を指定した場合はその型の全域内に収めること（assert による事前条件）。
差を符号なし整数で表現し、必要なビット数（B）だけ層を構築する。
例えば `[0,10^9]` では30層、`[-10,10]` では5層、lo == hi では0層。
`bit_width()` で層数を取得できる。

insert / set / assign する値は指定済みの値域内であること（assert による事前条件）。
クエリのしきい値は値域外でも構わない。値域を動的に拡大する機能はない。
clear / assign(a) は指定済みの値域を維持する。

## 座標圧縮版

```cpp
#include "data-structure/wavelet-matrix/compressed-dynamic-wavelet-matrix.hpp"

std::vector<long long> a{100, -50};
std::vector<long long> universe{100, -50, 500, 1000000000000000000LL};

CompressedDynamicWaveletMatrix wm(a, universe);
wm.insert(1, 500);       // 初期列にはないが登録済み
wm.set(0, 1000000000000000000LL);
wm.less(0, 3, 300);      // 1（未登録のしきい値も可）
```

あらかじめ、初期列と将来 insert / set する値を含む universe を指定する。
登録する値は第1テンプレート引数の値域内であること（assert による事前条件）。
事前に重複を除去して順位へ変換するため、K 種類の値で B = ceil(log2 K) 層
（K <= 1 なら0層）まで削減できる。
1引数で構築すると初期列の値だけが登録される。
空の初期列で将来の値を登録する場合は `CompressedDynamicWaveletMatrix wm({}, universe);`。

`registered(x)` で登録済みかどうかを確認できる。
未登録の値の挿入・更新は事前条件違反で、動的な対応表の拡張・再圧縮はしない。
`assign(a,universe)` により登録値の集合ごと再構築できる。
`assign(a)` / clear はもとの universe を維持する。

## API

添字・順位は0-indexed、区間は半開区間 [l,r)。全てのクエリは const。
頻度ベースのクエリは空区間で0。kth / min / max は非空区間が前提。
挿入位置は 0 <= pos <= size()、削除・更新・アクセス位置は 0 <= pos < size()。

| API | 意味 |
| --- | --- |
| size(), empty(), bit_width() | 要素数、空判定、ビット層数 |
| operator[](i) | i 番目の値 |
| kth(l,r,k), kth_largest(l,r,k) | 小さい方 / 大きい方から k 番目 |
| min(l,r), max(l,r) | 最小値 / 最大値 |
| count(l,r,x) | x と等しい要素数 |
| less(l,r,x), less_equal(l,r,x) | x 未満 / 以下の要素数 |
| greater(l,r,x), greater_equal(l,r,x) | x より大きい / 以上の要素数 |
| freq(l,r,x,y) | x 以上 y 未満の要素数。x >= y なら0 |
| insert(pos,x) | pos の直前に挿入 |
| erase(pos) | pos の値を削除して旧値を返す |
| set(pos,x) | pos の値を更新して旧値を返す |
| push_back(x), pop_back() | 末尾挿入 / 削除（pop_back は旧値を返す） |
| clear(), assign(a) | 全削除 / 初期列の再構築（登録値域を維持） |

各 value_type の最小値・最大値も安全に処理する。freq は右端の値を含まないため、
型の最大値を含む上側の範囲には greater_equal / less_equal などを用いる。
最大値 + 1 をしきい値として渡す必要はない。

## 計算量と実装

N を列長、B を必要なビット層数とする。通常版の構築は O(N(B+1)) 時間。
クエリと更新は O(1+B log(N+2))（Pool拡張は償却）、size / empty / bit_width は O(1)。
使用中のノードのメモリは O((N+1)B+1) ビット、構築時の一時メモリは O(N) ワード。
Pool の確保容量は過去の最大ノード数にも依存する。
座標圧縮版では値変換に O(log(K+2))（順位から値への復元は O(1)）、
対応表に O(K) ワード、登録表の構築に O(M log(M+2))（M = universe の入力数）を追加する。

構築時は各層のビット列を64bit単位に直接パックし、DynamicBitVector の assign_packed に渡す。
AVX2 が有効かつ値域幅が32bit以下なら、構築時のキー配列を32bit化し、SIMDでビットを抽出する。
128bit型でも値域の差が64bit以内なら構築時のキー配列を64bitに収める。
64bit以下の型を指定した場合はキー演算に128bit型を使用しない。
ビット列のパック自体は値域型によらず64bit単位で、DynamicBitVector の構造は共通。
各層の0の個数は DynamicBitVector の count0() から O(1) で取り出す。
kth / count / less は rank1_pair、アクセスは access_rank、
挿入・削除は insert_rank / erase_rank を用いる。

点更新は単純に全層で erase + insert するのではなく、更新前後の位置を追跡する。
位置が一致する層では set_rank を、異なる層では move_rank を使う。
move_rank は削除・挿入の共通Internalでの累積和更新を融合し、同一Leafなら移動範囲だけをシフトする。
これにより値の共通上位bitをたどる経路や位置が再び一致した層で、余分な下降・再平衡を避ける。

## 検証・ベンチマーク

- `test/dynamic-wavelet-matrix-test.cpp`：通常版・座標圧縮版、64bit境界、固定値域、
  型指定（符号付き・符号なし8/16/32/64/128bit）、128bit端点・31/32/33/63/64/65/127/128層の境界、
  両prefix・混合整数型入力、0層、全位置の小規模全列挙、固定 seed の乱択更新、7万要素からの削除・再利用。
- `verify/lc_point_set_range_frequency*.cpp`：Library Checker の Point Set Range Frequency。
- `verify/dynamic-wavelet-matrix-stress.cpp`：7万要素の64bit整数列への乱択変更と参照比較。
- `benchmark/wavelet-matrix/dynamic/`：狭い値域 / 64bit全域で、build、query（access / kth / freq /
  count の混合）、insert、erase、set、mixed（更新・クエリ混合）を通常版と座標圧縮版で比較する。
  既存の12ワークロード×2実装=24ケースに、32bit prefix版の6ケースを追加する。
  通常は初期10万要素・10万操作、erase は初期20万要素。
  build は初期10万要素の構築のみ。生成器は独立した vector で期待出力を計算する。
  正解照合には各操作の返り値と最終全要素を使う。
  既存の測定記録との連続性のため、`normal` / `compressed` は64bit prefix版、
  `normal32` は32bit prefix版を明示的に測定する。

```sh
python3 benchmark/run.py --target wavelet-matrix/dynamic --runs 5
python3 benchmark/run.py --target wavelet-matrix/dynamic/mixed_wide --runs 5
```

読み取り専用クエリでも更新可能なデータ構造を使うコストがある。
更新のない問題では静的版を優先し、値域と登録値数に応じて通常版・座標圧縮版を選ぶ。
