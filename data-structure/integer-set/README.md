# IntegerSet / IntegerMultiSet

整数専用の順序付き set / multiset。分岐のないパスを圧縮した
Patricia Trie を使う。昇順固定で、符号付き・符号なしの標準整数型
（64bit 以下、bool を除く）を扱える。値域の事前指定や座標圧縮は不要。

```cpp
#include "data-structure/integer-set/integer-set.hpp"

IntegerSet<> s;  // long long が既定
s.insert(42);
s.insert(-7);
auto it = s.lower_bound(0);  // 42
auto rank = it - s.begin();  // 1
auto smallest = s[0];        // -7

IntegerMultiSet<> ms;
ms.insert(5);
ms.insert(5);
ms.erase(5, true);           // 1個削除
```

## API

BSet / BMultiSet に合わせた名前・戻り値を採用した。

| 操作 | 意味 | 計算量 |
| --- | --- | --- |
| `size(), empty()` | 重複を含めた要素数、空判定 | O(1) |
| `insert(x)` | iterator と挿入成功フラグ（Multi は常に true） | O(W) 償却 |
| `erase(x, single_erase=false)` | 全同値キー（true なら1個）を削除し、削除数を返す | O(W) |
| `erase(it)` | iterator の1要素を削除し、次の iterator を返す | O(W) |
| `find(x), contains(x), count(x)` | キー検索、存在判定、出現数 | O(W) |
| `lower_bound(x), min_ge(x)` | x 以上の最初の要素（なければ end） | O(W) |
| `upper_bound(x), min_gt(x)` | x より大きい最初の要素（なければ end） | O(W) |
| `max_lt(x), max_le(x)` | 最大の x 未満 / 以下の要素（なければ bbegin） | O(W) |
| `equal_range(x)` | 同値キーの半開 iterator 範囲 | O(W) |
| `nth(i), operator[](i)` | 0-indexed の順位アクセス（nth(size()) は end） | O(W) |
| `order_of_key(x)` | x 未満の要素数（順位） | O(W) |
| `min_xor_key(x), max_xor_key(x)` | x との XOR 値を符号なしとして最小 / 最大にする格納キー（非空が前提） | O(W) |
| `begin(), end(), bbegin()` | 先頭、終端、先頭の直前の番兵 | O(1) |
| `++it, --it, *it` | iterator の移動・参照 | O(1) |
| `it+n, it1-it2` | 任意位置への移動・順位差 | O(W) |
| `assign(first,last), rebuild()` | 範囲から再構築、Pool のコンパクト化 | O(NW) 償却 |

W は Key のビット幅。範囲コンストラクタ、範囲 insert、reverse iterator、
copy/move、swap、clear にも対応する。公開サイズ・iterator 差は BSet と
同じ std::size_t / std::ptrdiff_t。サイズ・順位・iterator の演算は
std::ptrdiff_t で表現可能な範囲を前提とする。

## B+tree 版との相違点

- 比較順は数値の昇順固定。任意比較器・split・merge は未対応。
- iterator のカテゴリは bidirectional。順位差や加減算も可能だが O(W)
  であるため、標準の random-access iterator とは宣言しない。
  `std::distance` ではなく `it - begin()` を使えば O(W)。
- 同じコンテナ内で別のキーを挿入・削除しても実要素 iterator は失効しない。
  重複数を変更したキーについては、そのキーの iterator がすべて失効する。
  Set の既存同値キーの挿入失敗は iterator を失効させない。
- 参照・ポインタは Pool の再確保または対象キー削除で失効する。
- clear、assign、rebuild、copy/move、swap は対象コンテナの iterator の
  維持を保証しない。split/merge を含む B+tree の全 iterator 契約とは異なる。

## 内部構造

符号付きキーは符号ビットを反転して比較順を保つ。Internal は分岐ビット、
共通 prefix の代表値、左右の子 ID、親 ID、重複を含む部分木要素数を持つ。
Leaf はキー・出現数と前後の Leaf ID を保持する。削除時は不要な分岐を
直ちに圧縮し、解放したノード ID を再利用する。

異なるキーが D 個の場合、非空時に Leaf が D 個、Internal が D-1 個。
Pool は過去の最大 D に応じた容量を維持する（clear でも保持、rebuild で
再構築できる）。ID は uint32_t で、番兵用 ID を除く範囲が上限。

## テスト・ベンチマーク

- `test/integer-set-test.cpp`: std::set / std::multiset との固定 seed 比較、
  符号付き・符号なし64bitおよび8bit、最小最大値、iterator、重複、削除・再挿入。
- `verify/`: Library Checker の Set Xor-Min / Predecessor Problem。
- `benchmark/integer-set/`: 同じフィクスチャで Patricia Trie と
  B+tree (NodeCapacity=8) を比較。両者とも公開 API を用いる。

```sh
python3 benchmark/run.py --target integer-set --runs 5
python3 benchmark/run.py --target integer-set/set/mixed64 --runs 5
python3 benchmark/run.py --target integer-set/multiset --runs 5
```

B+tree は Cap8 固定（この比較では --caps の影響なし）。set は
20/30/64bit 一様分布、multiset は12bit の重複多発分布で混合操作を行う。
単一操作は set の64bit、multiset の12bit で insert / erase /
lower_bound / access / rank / iterate を計測する。
入出力・初期構築は計測外、各クエリの返り値と最終全要素を独立した
std::set / std::multiset 等で生成して照合する。rank の比較は両者とも
`lower_bound(x) - begin()` を使用する。
