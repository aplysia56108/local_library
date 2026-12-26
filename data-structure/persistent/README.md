# 永続データ構造（Persistent Data Structures）

すべて完全永続。コピーは O(1)、更新 API は元のハンドルを変更せずに
新しいハンドルを返す。添字は 0-indexed、区間は半開区間 [l,r)。
範囲外アクセスは assert の対象。値の取得はコピーで行い、更新後の
再確保で無効になる参照を公開しない。

## 一覧

| ヘッダー | 型 | 操作 |
| --- | --- | --- |
| [persistent-array.hpp](persistent-array.hpp) | `PersistentArray<T, B=8>` | get, set |
| [persistent-segtree.hpp](persistent-segtree.hpp) | `PersistentSegtree<Monoid>` | get, set, prod, all_prod, max_right, min_left |
| [persistent-union-find.hpp](persistent-union-find.hpp) | `PersistentUnionFind<B=8>` | leader, same, size, merge, component_count |
| [persistent-lazysegtree.hpp](persistent-lazysegtree.hpp) | `PersistentLazySegtree<Monoid, Action>` | Segtree の操作 + apply, all_apply |
| [persistent-sequence.hpp](persistent-sequence.hpp) | `PersistentSequence<Monoid>` | get, set, prod, reverse_prod, all_prod, all_reverse_prod, insert, erase, split, merge, reverse |

全コンテナで `size()` と `empty()` を提供（Union Find の size は頂点数、
size(p) は連結成分のサイズ）。
配列・セグメント木・可変長列は `operator[]` でも値を取得できる。

## 使い方

### PersistentArray

```cpp
#include "data-structure/persistent/persistent-array.hpp"

const PersistentArray<long long> a(10, 0);
const auto b = a.set(3, 100);
const auto c = a.set(3, 200);
assert(a[3] == 0);
assert(b[3] == 100);
assert(c[3] == 200);
```

初期値を指定せずに構築した場合は T{} を用いる。
std::vector<T> からも構築可能。B は 2 以上の 2 の冪。

### PersistentSegtree / PersistentLazySegtree

通常のモノイド定義（common/monoid.hpp）と作用定義（common/action.hpp）を利用。
Monoid は value_type / op(a,b) / e() を持つ型。
Action は action_type / mapping(f,x,size) / composition(f,g) を持つ型で、
composition(f,g) は g の後に f を実行する。作用の単位元・等値比較は不要。

```cpp
#include "data-structure/persistent/persistent-segtree.hpp"
#include "data-structure/persistent/persistent-lazysegtree.hpp"

const PersistentSumSegtree a(5, 1);
const auto b = a.set(0, 10);
assert(a.all_prod() == 5 && b.all_prod() == 14);

using RangeAdd = Action<long long, long long,
    [](long long f, long long x, std::size_t n) {
      return x + f * static_cast<long long>(n);
    },
    [](long long f, long long g) { return f + g; }>;
const PersistentLazySegtree<SumMonoid, RangeAdd> c(5, 1);
const auto d = c.apply(1, 4, 10);
assert(c.all_prod() == 5 && d.all_prod() == 35);
```

ラムダから直接指定する `PersistentSegtreeWithOp<T, Op, E>`、
`PersistentLazySegtreeWithOp<T, F, Op, E, Mapping, Composition>` も提供。
max_right/min_left は ACL と同様に単調な述語と f(e())==true が前提。
点更新 set はその要素の過去の遅延作用をすべて反映した後、値を置換する。

### PersistentUnionFind

```cpp
#include "data-structure/persistent/persistent-union-find.hpp"

const PersistentUnionFind<> a(5);
const auto b = a.merge(0, 1);
const auto c = b.merge(1, 2);
assert(!a.same(0, 1));
assert(b.size(0) == 2);
assert(c.size(0) == 3);
```

### PersistentSequence

```cpp
#include "data-structure/persistent/persistent-sequence.hpp"

const PersistentSumSequence a(std::vector<long long>{1, 2, 3});
const auto b = a.insert(1, 5);  // [1, 5, 2, 3]
const auto c = b.reverse(1, 4); // [1, 3, 2, 5]
auto [l, r] = c.split(2);
const auto d = r.merge(l);      // [2, 5, 1, 3]
assert(d.prod(0, 2) == 7);
```

`PersistentSequenceWithOp<T, Op, E>` によりラムダ指定も可能。
merge は異なる初期列・同一バージョン同士にも対応。元の列は変更されない。
reverse() は列全体の反転、reverse(l,r) は区間反転。
区間への遅延作用は未対応（必要なら PersistentLazySegtree を固定長で使用）。

## 実装・計算量

| データ構造 | 構築 | 更新・主クエリ | 1 更新あたりの追加空間 |
| --- | --- | --- | --- |
| Array | O(N+B log_B(N+1)) | get O(1+log_B N)、set 償却 O(1+B log_B N) | O(1+B log_B N) |
| Segtree / LazySegtree | O(N) | O(1+log N)、更新は償却 | O(1+log N) |
| UnionFind | O(N+B log_B(N+1)) | leader/same/size O((1+log N)(1+log_B N))、merge はさらに償却 O(1+B log_B N) | O(1+B log_B N) |
| Sequence | O(N) | O(1+log N)、merge O(1+log(N+M)) | 同左 |

モノイド演算・作用・述語・値コピーは O(1) とする。
all_prod と全体反転は O(1)、LazySegtree の all_apply は償却 O(1)。

- Array は分岐数 B の固定長 radix tree。葉と内部ノードのプールを分離。
- Segtree / LazySegtree は同じ二分木実装を使用し、遅延なし版は遅延フィールドを省略。
  読み取りは遅延作用を引数で引き継ぐためノードを生成しない。
- UnionFind は永続配列と union by size を使用し、経路圧縮は行わない。
- これら4種は同じ初期コンテナから派生した全バージョンで追記専用プールを共有する。
  ノードIDは32bit。個別ノードの回収はせず、最後のハンドルの破棄で一括解放する。
  vector の再確保があるため更新時間は償却評価。プールの同時書き込みは非対応。
- Sequence は葉に値を置くAVL rope。共有参照を使い、任意の木の merge と
  全体反転の O(1) 化を実現。到達可能なノードだけを保持し、破棄コストは回収数に比例する。
- 計算量は空コンテナや N=1 の場合にも適用できるよう、対数部分は適宜 1 以上とする。

## テスト

test/ は軽量な単体・乱択比較テスト。
verify/lc_persistent_unionfind.cpp は Library Checker の Persistent Union Find 用提出コード。
