# B+tree ライブラリ（共通部品と公開 API）

公開 API の入口は [../README.md](../README.md)。ここでは共通実装の型、
所有権、不変条件、拡張方法を説明します。

## ファイルの役割

| ヘッダ（`bplustree-*.hpp`） | 役割 |
| --- | --- |
| `node-pools` | 3種類の Pool、ID の符号化、事前確保、部分木回収 |
| `node` | NodeBase / Leaf / Node / NodeCRTP / BottomNode / UpperNode、局所構造操作 |
| `node-access` | 内部ノード ID から具象型への呼び出し境界 |
| `base` | 木の所有権・番兵・位置操作・経路更新・split / merge / reverse |
| `iterator` | Leaf ID による安定 iterator、position / value epoch |
| `setter` | iterator を持つ点更新 Proxy |
| `aggregate` | Segtree / LazySegtree の Traits、積・境界探索・遅延作用 |
| `set-traits` | Set / Multiset の最左 Leaf ID キャッシュと更新 hook |

## データ構造と所有権

- **1要素1Leaf**：Leaf は実要素1個（または番兵）を持ちます。内部ノードは子 ID・部分木サイズ・必要な集約情報を保持します。
- **3種類の Pool**：同じ Traits を使う木は `NodePools<Traits>` の Leaf / BottomNode / UpperNode Pool を共有します。`id_type` は `std::uint32_t`、`position` / `level` は `std::uint8_t`。NodeCapacity は4～255です。
- **タグ付き ID**：Leaf は最上位 bit が0（31bit）、BottomNode は先頭2bitが10、UpperNode は11（各30bit）。`null_id = 0xffffffff` はどのノードにも割り当てません。Upper の生 ID の上限は `0x3ffffffe` です。
- **所有者**：各 Base は `root_` が指すノード木を所有し、さらに **木ごとに固有な2個の番兵 Leaf ID**（`bbegin_` / `end_`）を保持します。`size()` は番兵2個を除いた実要素数です。
- **固定番兵**：`bbegin()` は先頭要素の直前、`end()` は末尾の直後。`swap`、`reverse`、`split`、`merge` でも各オブジェクトの番兵 ID は変わりません。内部では番兵の **位置** を交換して整合させます。
- **安定 ID**：実要素の Leaf ID は木の構造変更で移動せず、iterator はその ID を保持します。`split` / `merge` / `swap` で要素が別の木へ移った場合も、その要素を指す iterator は同じ ID を追跡します。
- **失効**：要素自身を削除するとその iterator は無効です。`clear` / `assign` / `rebuild` などで作り直した旧要素の iterator も無効になります。Pool は消去済み ID を再利用するため、失効後に使ってはいけません。

Pool は `inline static constinit ObjectPool` で管理し、関数内 static の初期化ガードを避けています。
Pool 内部の `std::vector` 拡張で **Leaf / BottomNode / UpperNode への C++ 参照・ポインタ** は無効になり得ます。
一方で、まだ解放されていない Leaf / BottomNode / UpperNode の **ID** は変わりません。
ノード参照を取得する前に `reserve_for_operation(leaves, bottoms, uppers)` で空き容量を確保するか、確保後に ID から参照を取り直します。
`Base` は挿入・構造変更・一括構築の開始時に必要容量を予約し、
`NodeCRTP::split<true>()` はその事前確保を前提に参照を再利用します。
`split<false>()`（既定）は Pool 拡張後に左側を ID から再取得します。
Pool は解放済みスロットを再利用しますが、即座に値のデストラクタを呼び出すわけではありません。
物理メモリ使用量は現在の要素数だけでなく、各 Pool の過去の確保量にも依存します。

## 主な公開 API

### Vector（位置指定の動的配列）

```cpp
Bplustree_Vector<long long, 32> v{1, 2, 3};
v(1) += 4;              // 1番目を 6 に更新
v.reverse();            // 全要素を反転
auto suffix = v.split(1);
v.merge(suffix);        // suffix は空になる
```

`get(i)`、`operator[](i)`、iterator の参照は **読み取り専用** です。
更新には `set(i, value)`、`operator()(i)` の Setter、`insert`、`erase` を使用します。
`split(index)` / `split(iterator)` は index / iterator 以降を新しい木として返し、
`merge(right)` は right の全要素を末尾につなぎ、right を空にします。
`reverse(first, last)` は半開区間を反転します。全体 `reverse()` はフラグと番兵位置の交換で O(1) です。

### Set / Multiset（比較器順序の集合）

```cpp
BSet<long long> s{ };        // 必要なキーは insert で追加
s.insert(3);
s.insert(7);
s.insert(10);
auto ge = s.lower_bound(7);
auto right = s.split_by_key(7);  // s={3}, right={7,10}
s.merge(right);                 // s={3,7,10}, right={}
```

`Bplustree_Set<Key, Type, Compare, NodeCapacity>` は protected 継承で位置指定の書換え・
反転を公開せず、iterator も const です。`SetType::Set` は等価キーを重複排除し、
`SetType::MultiSet` は重複を保持します。順序は `Compare` が定義する厳密弱順序です。

- `lower_bound(key)` / `upper_bound(key)`、`find`、`contains`、`count` を提供。`max_lt` / `max_le` で該当キーがなければ `bbegin()` を返し、`min_ge` / `min_gt` でなければ `end()` を返します。
- `split(iterator)`：その位置以降、`split_by_index(k)`：最初の k 個より後、`split_by_key(key)`：比較器順で key 以上（等価キーを含む）を右側に分離します。右側には比較器を **コピー** するため `Compare` はコピー構築可能である必要があります。
- **`merge(right)` は `std::set::merge` と異なる「順序付き連結」** です。左右が同じ順序関係を持ち、Set では `compare_(max(left), min(right))`、Multiset では `!compare_(min(right), max(left))` を満たすことが前提です。right は空になります。要素ごとの再検索・重複解決は行いません。
- Set の Node は最小キーの参照ではなく **最左 Leaf ID `min_leaf_id`** をキャッシュします。構造変更時の `refresh_metadata()` と、番兵位置交換時の `refresh_on_leaf_swap` フックでキャッシュを保ちます。
- 通常のコピーは要素をコピーします。ムーブ構築は空のオブジェクトとの交換で、元の木を空にします。**ムーブ代入は Base の swap ベース**なので、移動元には代入先の旧要素が残ります。比較器の移動後の状態については、その比較器型の要件に従います。

異なる状態の比較器（順序関係が異なるもの）を持つ Set を `merge` してはいけません。
境界の値だけでは比較器全体の整合性を証明できないため、呼び出し側が保証します。

### Segtree / LazySegtree（集約・遅延更新）

```cpp
SumSegtree seg{1, 2, 3};
auto total = seg.prod(0, 3);  // [0,3) のモノイド積
seg(1).prod_right(5);        // a[1] = op(a[1], 5)
seg.reverse(0, 3);
auto back = seg.reverse_prod(0, 3);

AddSumLazySegtree lazy{1, 2, 3};
lazy.apply(0, 2, 10);        // [0,2) に作用
lazy(2).apply(4);            // 1点に作用
lazy.all_apply(1);
```

`AggregateTree` は順方向・逆方向の区間積を Node に保持し、Leaf 自身には集約値を持ちません。
`prod(l,r)` / `reverse_prod(l,r)` は半開区間の積、`all_prod()` / `all_reverse_prod()` は全体積です。
`max_right(l, pred)` と `min_left(r, pred)` は境界探索です。
`right_bound` / `left_bound` はその別名です。
空区間に対する `pred(e()) == true` は要求しません。非空区間の積が単位元と等しくなる場合はその値で述語を呼び出し得ます。区間を広げたときに
`true` から `false` へのみ遷移する述語を使ってください。

LazySegtree の `Action::mapping(f, x, size)` は長さ size の区間積への作用、
`Action::composition(f, g)` は **先に g、次に f** を適用する合成です。
Leaf では未伝搬作用を持たず、作用が届いた時点で実要素を書き換えます。
Node は `pending` と積を管理します。作用の単位元や等価比較の実装は必須ではありません。
反転後の区間積も正しくなるよう mapping が定義されている必要があります。
`ReverseInvariant = true` は、区間積が要素の並び順の反転に対して不変である場合だけ指定してください。

## Setter と iterator

`Bplustree::Setter<Tree>` は **Iterator を保持する点更新 Proxy** です。
`operator=(value)`、`+=` などの複合代入、前置 `++` / `--` は要素を更新して Setter を返します。
後置 `++` / `--` は **更新前の値** を返します。
`val()` は現在値を値として返し、`prod(value)` / `prod_right(value)` / `prod_left(value)` は
モノイド演算を右・左から適用する **void の更新操作** です。
Action に対応する木では `.apply(f)` が1要素への作用を行います。
Setter の演算子・メソッドは、要素型・Monoid・Action が対応する場合だけ利用できます。

iterator は Leaf Pool ID によって要素を識別し、コンテナへのポインタは持ちません。
C++20 の `std::random_access_iterator` コンセプトを満たしますが、**任意距離移動や差分が O(1) とは限りません**。
`++` / `--` は同じ BottomNode 内であれば直接 Leaf ID を移動できます（Lazy なしの場合、position 検証済み）。
Lazy なしの隣接移動は、境界では祖先から隣の部分木の端へ降ります。Lazy ありでは
`advance` を使って位置と value epoch を検証し、値を読む際に必要な作用を伝搬します。
**別々の木に所属する iterator 同士の引き算・順序比較は行わないでください**。

### position / value epoch

`IteratorEpoch<Traits>` の `position` と `value` は Traits 単位で共有されます。
`reverse()` は position だけ、区間 `apply()` は value だけを失効させます。
構造操作（`insert`、`erase`、`split`、`merge`、`swap`、`assign` 等）は両方を失効させます。
iterator の参照や移動時に世代が合わなければ経路を再検証し、
未伝搬の反転（position）と作用（value）を必要に応じて実体化します。

`Traits::lazy = false`（未指定時も false）なら、値 epoch の追跡・確認を `if constexpr` で除外します。
遅延作用を実装するカスタム Traits は `static constexpr bool lazy = true;` を明示してください。
世代は **キャッシュの妥当性** の管理であり、iterator の等値性は Leaf ID で判断します。
同じ Traits の無関係な木の更新でも、保守的にキャッシュが失効する場合があります。

## 独自 Traits と内部実装

### 型構成

```text
Traits::NodeBase  (parent, position)
├─ Traits::Leaf   (value, size=count=1)
└─ Traits::Node   (children, count, size, level, is_reversed, 追加 metadata)
   ├─ Traits::BottomCRTP  (NodeCRTP<..., BottomNode, true>)
   │  └─ Traits::BottomNode (level=0、子は Leaf)
   └─ Traits::UpperCRTP   (NodeCRTP<..., UpperNode, false>)
      └─ Traits::UpperNode (level>=1、子は Bottom/Upper、sizes / counts)
```

`Traits::Node` は共通フィールドと既定 hook の基底です。
`Traits::UpperCRTP` / `BottomCRTP` は共通操作を具象型へ静的に委譲します。
Set / Aggregate はそれぞれこの CRTP を継承し、metadata の更新 hook を追加しています。
`NodeAccess::get(id)` は共通の `Node&` を取得する境界、`NodeAccess::with(id, callback)`
（`Pools::with_node`）は Bottom/Upper を判定して具体型を渡す境界です。
型がすでに分かる経路では `Pools::get<NodeType::Bottom/Upper/Leaf>(id)` や
`get_parent()` を利用し、タグ判定と同じ参照の再取得を増やさないでください。

### 構造操作の契約

- `children[0,count)` が有効範囲。余った領域は未規定。
  挿入中には一時的に count == NodeCap となり、分割後は count < NodeCap。
- `size` は部分木内の全 Leaf 数（番兵を含む）、`count` は直下の子の個数。
  Upper の `sizes[i]` / `counts[i]` は各子の size/count のキャッシュ。
  Bottom の子は常に size=count=1 なので配列を持たない。
- 実要素の Leaf を移動せず、子 ID・親 ID・親内 position を付け替える。
  `move_child_ref` は取得済みの子参照を使い、`move_child` は ID から取得する。
  `shift_child` は同一親内のシフトでキャッシュをコピーして更新する。
  `move_children` は移動元の末尾区間をまとめて移し、size/count を一括更新する。
- `move_child<false>` は同一親内の移動（size 差分なし）、
  `move_child<true,false>` は移動元の size/count を変更しない追加、
  `move_child<true,true>` は移動元の末尾を切り離す追加。移動元を縮める場合は後ろから処理する。
- `sync_parent()` は親の sizes/counts に自身の最新値を反映する。
  祖先の size 差分伝搬は Base が担当する。
  `refresh()` は具象型の `refresh_metadata()` を呼ぶだけで、count=0 の
  ノードへの呼び出しは避ける（Set の最左 Leaf が存在しないため）。
  構造変更の途中で一時的にキャッシュや子の範囲が不整合になったノードは検索しない。
- `push_reverse()` は反転フラグを切り替え、派生 hook を呼ぶ。
  `apply_reverse()` は子の物理順・position・キャッシュを同期して反転を子へ伝搬。
  `materialize()` は反転を実体化してから Lazy を伝搬する。
  `locate<false>` は位置のみ確定し、`locate<true>` は値も確定する。
- `recycle<true>(id)` は部分木全体、`recycle<false>(id)` はノード自身だけを回収する。
  固定番兵を再利用する場合は、旧木から回収されないように切り離す。

### 独自 Traits

基本 Traits と同様に `T`、`kNodeCapacity`、`kNodeHalf`、`NodeBase`、`Leaf`、
`Node`、`UpperNode`、`BottomNode`、`UpperCRTP`、`BottomCRTP` を定義します。
集約値を追加する場合は共有 Node にフィールドを置き、両具象ノードから
`refresh_metadata()` を呼び出せるようにします。実装例は
[SumTraits の拡張テスト](test/bplustree-extension-test.cpp) を参照してください。
旧 `Traits::Internal`、`Internal<Traits>`、`IsReversible` / `IsMergable` は現在の API では使いません。

Lazy なしは `lazy = false`（省略可）、Lazy ありは `lazy = true` とし、
`pending` の真偽で未伝搬作用が分かるようにします。
`apply_lazy()` はその作用を子へ伝搬、`push_reverse_impl()` は反転と追加 metadata の整合性を維持します。
独自の作用を登録した時は `IteratorEpoch<Traits>::invalidate_value()` を呼ぶ必要があります。
[Lazy の経路テスト](test/bplustree-lazy-locate-test.cpp) も参照してください。

## 計算量・検証方針

NodeCapacity を B、現在の木の高さを h、実要素数を N とします。
一括構築や挿入による成長時には高さは対数的ですが、単点 erase は空ノードの除去と根の縮小を行うだけで最低充填率までは保証しません。大量の削除後は h を現在の N のみによる対数と断定できません。
以下は値のコピー・演算を O(1) とし、追加確保による Pool 再配置を除いた目安です。

| 操作 | 計算量（概ね） |
| --- | --- |
| `size`、`empty`、`all_prod`、`all_reverse_prod` | O(1) |
| 全体 `reverse()`（Vector / Segtree / LazySegtree） | O(1) |
| `get`、`nth`、`set`、位置指定 `insert` / `erase` | O(Bh) |
| `split` / 順序付き `merge`、部分 `reverse` | O(Bh) |
| `prod`、`reverse_prod`、区間 `apply`、境界探索 | O(Bh)（演算・述語 O(1) を仮定） |
| `erase(first,last)` | O(Bh + K)（Kは回収する部分木のノード総数） |
| `all_apply` | O(Bh)（番兵を作用対象に含めない） |
| `assign` / 一括構築 | O(N + K)（Nは新要素数、Kは旧木の回収ノード数） |
| `rebuild` | 走査と一括構築・旧木回収 |
| Set / Multiset の範囲 `assign` | ソート済み O(N + K)、その他 O(N log N + K) |
| 非 Lazy の検証済み iterator の隣接移動 | 同じ BottomNode 内 O(1)、境界 O(h)（未伝搬反転の実体化を除く） |
| iterator 任意距離移動・差分、未検証経路 | 最悪 O(Bh) |

`resize` の増加は単点挿入を繰り返します（空の木に対する一括 `assign` の場合を除く）。
`clear` / `assign` は旧要素の再利用可能 ID を回収します。
現在の実装は一般的な例外安全性の強い保証を目的としていません。

軽量な機能・回帰テストは `data-structure/btree/components/test/` および
`data-structure/btree/test/` に置きます。重い乱択・ストレス・性能比較は
`verify/` またはベンチマーク側で実施します。

リファクタリングの優先順位は、正しさと公開 API を維持した上で、次の通りです。

1. パフォーマンス（速度・メモリ・計算量）。
2. 複数箇所にある同じ処理の共通化。
3. 意味が伝わる範囲での簡潔な変数名。
4. 実装量の削減・不要なファイルや旧 API の整理。

型が確定した経路、事前確保、子キャッシュ、一部の erase に付いた noinline は
性能のために意図的に残す場合があります。共通化・短縮で性能退行が生じる場合は採用しません。
同一入力・同一 CPU・同一コンパイル設定で A/B 比較し、容量別・操作別に退行がないか確認します。

ライブラリを変更するときは **通常の操作列だけでなく、保持済み iterator、固定番兵、
split / merge 後の木の再利用、Set の min_leaf_id、反転と Lazy の混在** も確認してください。

## 実験: level をテンプレート引数とする位置探索

`NodeAccess::locate` の入口で実行時の `level` を一度判定し、下降中は
`locate<WithLazy, Level>` から `Level - 1` を渡す。Level 0 は Bottom、
Level 1 は Bottom を子に持つ Upper、Level 2 以上は Upper を子に持つ Upper。
子の型判定と、位置探索中の反転・標準 Lazy の伝搬先の判定をコンパイル時に行う。

- `BPLUSTREE_STATIC_LEVEL_LIMIT` は 0～31（デフォルト 8）。
- 0 は従来の動的下降。上限を超える高さでも従来の下降へフォールバックする。
- 設定は翻訳単位間で統一する。ノードのレイアウト、ID、Pool は変更しない。
- 挿入・削除・分割・結合、区間積などの構造・集約処理は従来どおり。
- `Level` の異なる実体化によるコードサイズの増加と、入口の switch のコストが
  あるため、実運用の上限はベンチマークから決める。

単独の実験用マイクロベンチマーク:

```sh
g++ -std=c++23 -O2 -DNDEBUG -I. -DNODE_CAP=8 \
    -DBPLUSTREE_STATIC_LEVEL_LIMIT=8 \
    benchmark/btree/static_level_experiment/measure.cpp -o /tmp/static-level
/tmp/static-level 300000 300000
size /tmp/static-level
```

出力は Vector のランダム取得、同（全体反転を混在）、LazySegtree のランダム取得、
同（全体反転・加算を混在）の順で、各行は計測時間 [ms] と checksum。
同じ入力・CPU で上限 0/4/8/16/31 を交互に実行する。
