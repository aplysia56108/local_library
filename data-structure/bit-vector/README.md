# DynamicBitVector

0/1 の動的な列に対して位置指定の挿入・削除・更新と rank / select を行う。
[eezCPLibrary の Dynamic Wavelet Matrix](https://github.com/28q/eezCPLibrary/blob/main/fast/data-structure/DynamicWaveletMatrix.hpp)
の packed B+tree という設計を参考にした独立実装。Dynamic Wavelet Matrix の各ビット層として利用できる。

```cpp
#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

DynamicBitVector b(std::vector<bool>{1, 0, 1, 1, 0});

auto n = b.rank1(3);           // 2: [0,3) の1の個数
auto p = b.select1(1);         // 2: 0-indexed で2番目の1
auto [l, r] = b.rank1_pair(1, 4); // {1, 3}

auto rank = b.insert_rank(2, false);  // 1: 挿入前の rank1(2)
auto [bit, before] = b.erase_rank(2); // {false, 1}
b.set(0, false);
```

## prefix のビット数

```cpp
DynamicBitVector<> b32;       // 既定の32bit prefix
DynamicBitVector<32> b32_2;   // 明示指定
DynamicBitVector<64> b64;     // 64bit prefix
```

32bit版では列長が UINT32_MAX 以下であること（超過時は std::length_error）。
64bit版は従来の long long の累積和を使用する。どちらも公開 API の添字・個数は long long。
変数宣言では型推論により `DynamicBitVector b(a);` と書けるが、
テンプレートの型引数・関数引数など型名が必要な場所では `DynamicBitVector<>` と書く。

## API

添字と順位は 0-indexed。rank は半開区間 [0, pos)。
挿入・rank には 0 <= pos <= size()、アクセス・削除・更新には
0 <= pos < size() が必要。select の k は非負で、存在しなければ size() を返す。

| 操作 | 戻り値・説明 | 計算量 |
| --- | --- | --- |
| `DynamicBitVector()` | 空のビット列 | O(1) |
| `DynamicBitVector(a), assign(a)` | vector の0/1から構築 | O(N) |
| `assign_packed(packed,n)` | uint64_t の配列にパック済みの n ビットから構築 | O(1+ceil(N/64)) |
| `size(), empty(), count0(), count1()` | サイズ、全体の0/1の個数 | O(1) |
| `operator[](pos)` | ビット | O(log(N+1)) |
| `rank1(pos), rank0(pos), rank(pos, bit)` | prefix 内の指定ビット数 | O(log(N+1)) |
| `rank1_pair(l,r)` | {rank1(l), rank1(r)}、0 <= l <= r <= size() | O(log(N+1)) |
| `access_rank(pos)` | {元のビット, rank1(pos)} | O(log(N+1)) |
| `select1(k), select0(k), select(k,bit)` | 指定ビットの k 番目の位置 | O(log(N+1)) |
| `insert_rank(pos,bit)` | 挿入前の rank1(pos) | O(log(N+1)) 償却 |
| `erase_rank(pos)` | {削除したビット, 削除前の rank1(pos)} | O(log(N+1)) 償却 |
| `set_rank(pos,bit)` | {更新前のビット, 更新前の rank1(pos)} | O(log(N+1)) |
| `move_rank(from,to,bit)` | {削除bit, 削除前 rank1(from), 挿入直前 rank1(to)} | O(log(N+1)) 償却 |
| `insert(pos,bit), erase(pos), set(pos,bit)` | 更新（erase / set は変更前のビットを返す） | O(log(N+1)) 償却 |
| `push_back(bit), pop_back()` | 末尾の挿入・削除（pop_back は削除したビットを返す） | O(log(N+1)) 償却 |
| `clear()` | 空にする。確保した Pool 容量は維持 | |

`assign_packed` の各 word は LSB-first（i 番目のビットは word i/64 の i%64 番目）。
要素数は ceil(n/64) に厳密に一致させ、最終 word の未使用ビットは無視する。

`move_rank(from,to,bit)` は `erase_rank(from)` の後に `insert_rank(to,bit)` を行うのと同じ。
**to は削除後の位置**（0 <= from,to < 元の size()、末尾挿入可）。サイズは変化しない。
同一Leafでは移動範囲のみシフトし、異なるLeafでは2経路の共通Internalで累積和の更新を融合する。
分割・結合・再分配が必要な場合は通常の削除・挿入に戻る。

rank を同時に取得する API は、Dynamic Wavelet Matrix での次の階層の位置決定に使う。
全ての融合 API の rank は **ビットの値によらず1の prefix 個数**。
0 の rank が必要なら pos - rank1(pos) で求める。

## 内部構造

- Leaf: 64個の uint64_t で4096bitを保持。256bitごとに uint16_t の累積和。
- Internal: 最大16分岐。子IDと長さ・1の個数の32bit（既定）または64bit累積和を持つ。
- Leaf と Internal は別々の連続 Pool。32bit ID で参照し、解放 ID を再利用する。
- 初期構築では Leaf を約75%の充填率で均等分割し、Internal を底から作る。
  packed 入力の場合も同じ分割を使い、word 境界に揃わない Leaf は隣接 word をシフトして構築する。
- Leaf が満杯になれば分割し、削除で1024bit未満になれば兄弟と結合または再分配する。
- Internal も8子未満で結合または再分配する（rootを除く）。rootが1子なら縮退する。
- `rank1_pair` は共通の下降経路を共有。access / insert / erase / set と rank の融合操作も
  別々の探索ではなく1回の下降と必要な構造変更で行う。

Leaf / Internal の固定サイズを定数とした計算量は上表の通り。平衡木の高さは現在の要素数に
対し対数。使用中のノードのメモリは O(N+1) ビットだが、Pool の容量は過去の最大ノード数にも
依存する。clear では容量を維持する。Pool のID空間は各種類につき 2^31-1 個まで。
AVX2 有効時は入力のパック・Leaf の word シフト、32bit prefix の一括更新を SIMD 化する。
CPU固有の最適化フラグはライブラリから強制しない。AVX2 が無効なら scalar 実装を使う。
読み取り専用インデックス・ノード容量のテンプレート調整は未実装。

## テスト・ベンチマーク

- `test/dynamic-bit-vector-test.cpp`: 空列、0/1のみ、word / group / Leaf 境界、
  std::vector との固定seed比較、rank/select、融合API、再分配、内部ノードの分割・結合、縮退。
- `verify/dynamic-bit-vector-stress.cpp`: 大規模の固定seedによる独立した vector 比較。
- `benchmark/bit-vector/`: packed 実装と既存の Bplustree_Segtree<SumMonoid,8> の比較。
  既存の計測記録との連続性を保つため `packed`（および既存の個別ケース）は64bit版、
  `packed32` は32bit版を明示的に計測する。

```sh
python3 benchmark/run.py --target bit-vector --runs 5
python3 benchmark/run.py --target bit-vector/mixed --runs 5
```

各ケースで同一入力を使い、独立した vector による期待出力と照合する。
B+tree は Cap8 固定で、融合操作の rank は公開 prod と更新を組み合わせて実現する。
select の比較は1の位置のみ（B+tree の max_right を利用）。
初期構築・入力・出力は計測外。ただし build ケースは構築のみ計測する。
`bit-vector/build_packed` はパック済みの入力からの構築時間を測定する（入力のパック自体は計測外）。
混合操作は1の割合50%、1%、99%を比較する。Peak RSS は入力・出力バッファも含む。
`bit-vector/move_rank` は10万要素・10万操作で、ランダムな両端と移動距離±256の局所操作を比較する。
