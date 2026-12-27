#pragma once

/**
 * @file
 * @par ユースケース
 * 内部実装。固定長の永続セグメント木と永続遅延セグメント木の共通実装。
 * 過去の版からの分岐や境界探索には公開の PersistentSegtree / PersistentLazySegtree を使う。
 */

#include <cassert>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include "data-structure/persistent/components/arena.hpp"

namespace persistent_detail {

struct NoAction {
  struct action_type {};
};
struct EmptyPending {};
template <class Action>
using Pending = std::conditional_t<std::is_same_v<Action, NoAction>,
                                   EmptyPending,
                                   std::optional<typename Action::action_type>>;

/**
 * @brief 点更新・区間作用を共有する固定長の完全永続セグメント木。
 * @tparam Monoid value_type, op(a,b), e() を持つモノイド。
 * @tparam Action action_type, mapping(f,x,size), composition(f,g) を持つ作用。
 * NoAction の場合は区間作用・遅延領域を持たない。
 * @details composition(f,g) は g の後に f を適用する。
 * 作用の単位元・等値比較は不要。更新は新しいハンドルを返す。
 * クエリはプールを変更しない。ノードは同一系列の最後のハンドルの
 * 破棄時にまとめて解放される。
 *
 * ### 計算量
 * 構築 O(N)、コピー・size・all_prod O(1)、
 * get/prod/max_right/min_left O(1+log N)、set/apply は償却 O(1+log N)。
 * 更新ごとの追加空間 O(1+log N)。演算・作用・述語は O(1) とする。
 */
template <class Monoid, class Action = NoAction>
class SegmentTree {
 public:
  using value_type = typename Monoid::value_type;
  using action_type = typename Action::action_type;

 private:
  static constexpr bool lazy = !std::is_same_v<Action, NoAction>;
  using Tag = Pending<Action>;
  struct Node {
    value_type val;
    Id left = 0, right = 0;
    [[no_unique_address]] Tag pending{};
  };

  std::shared_ptr<Arena<Node>> pool = std::make_shared<Arena<Node>>();
  long long n = 0;
  Id root = 0;

  template <class F>
  Id build(long long l, long long r, const F& f) {
    if (r - l == 1) return pool->append({f(l)});
    const auto m = l + (r - l) / 2;
    const auto a = build(l, m, f), b = build(m, r, f);
    return combine(a, b);
  }

  Id combine(Id a, Id b) const {
    return pool->append({Monoid::op((*pool)[a].val, (*pool)[b].val), a, b});
  }

  // later は earlier より後に適用する。
  static Tag compose(const Tag& later, const Tag& earlier) {
    if constexpr (lazy) {
      if (!later) return earlier;
      if (!earlier) return later;
      return Action::composition(*later, *earlier);
    } else {
      return {};
    }
  }

  static value_type mapped(const Tag& f, const value_type& val, long long len) {
    if constexpr (lazy) {
      if (f) return Action::mapping(*f, val, len);
    }
    return val;
  }

  Id apply_node(Id id, const action_type& f, long long len) const requires(lazy) {
    Node x = (*pool)[id];
    x.val = Action::mapping(f, x.val, len);
    if (len > 1) x.pending = compose(Tag{f}, x.pending);
    return pool->append(std::move(x));
  }

  // 更新時だけ遅延作用を子のコピーへ伝える。既存ノードは不変。
  std::pair<Id, Id> children(const Node& x, long long l, long long m, long long r) const {
    auto a = x.left, b = x.right;
    if constexpr (lazy) {
      if (x.pending) {
        const auto f = *x.pending;
        a = apply_node(a, f, m - l);
        b = apply_node(b, f, r - m);
      }
    }
    return {a, b};
  }

  Id set_impl(Id id, long long l, long long r, long long p,
              const value_type& x) const {
    if (r - l == 1) return pool->append({x});
    const auto m = l + (r - l) / 2;
    auto [a, b] = children((*pool)[id], l, m, r);
    if (p < m) a = set_impl(a, l, m, p, x);
    else b = set_impl(b, m, r, p, x);
    return combine(a, b);
  }

  Id apply_impl(Id id, long long l, long long r, long long ql, long long qr,
                const action_type& f) const requires(lazy) {
    if (qr <= l || r <= ql) return id;
    if (ql <= l && r <= qr) return apply_node(id, f, r - l);
    const auto m = l + (r - l) / 2;
    auto [a, b] = children((*pool)[id], l, m, r);
    a = apply_impl(a, l, m, ql, qr, f);
    b = apply_impl(b, m, r, ql, qr, f);
    return combine(a, b);
  }

  value_type prod_impl(Id id, long long l, long long r, long long ql,
                       long long qr, const Tag& carry) const {
    if (qr <= l || r <= ql) return Monoid::e();
    const auto& x = (*pool)[id];
    if (ql <= l && r <= qr) return mapped(carry, x.val, r - l);
    const auto m = l + (r - l) / 2;
    const auto next = compose(carry, x.pending);
    return Monoid::op(prod_impl(x.left, l, m, ql, qr, next),
                      prod_impl(x.right, m, r, ql, qr, next));
  }

  template <bool Right, class F>
  long long bound(Id id, long long l, long long r, long long p,
                  const Tag& carry, value_type& acc, const F& f) const {
    if constexpr (Right) {
      if (r <= p) return -1;
    } else {
      if (p <= l) return -1;
    }
    const auto& x = (*pool)[id];
    if (Right ? p <= l : r <= p) {
      const auto val = mapped(carry, x.val, r - l);
      auto candidate = Right ? Monoid::op(acc, val) : Monoid::op(val, acc);
      if (f(candidate)) {
        acc = std::move(candidate);
        return -1;
      }
      if (r - l == 1) return Right ? l : r;
    }
    const auto m = l + (r - l) / 2;
    const auto next = compose(carry, x.pending);
    if constexpr (Right) {
      const auto a = bound<Right>(x.left, l, m, p, next, acc, f);
      return a != -1 ? a : bound<Right>(x.right, m, r, p, next, acc, f);
    } else {
      const auto b = bound<Right>(x.right, m, r, p, next, acc, f);
      return b != -1 ? b : bound<Right>(x.left, l, m, p, next, acc, f);
    }
  }

 public:
  SegmentTree() = default;

  /// @brief n 個の x で構築。
  explicit SegmentTree(long long n, const value_type& x = Monoid::e()) : n(n) {
    assert(n >= 0);
    if (n) root = build(0, n, [&](long long) { return x; });
  }

  /// @brief 初期配列から構築。
  explicit SegmentTree(const std::vector<value_type>& v) : n(v.size()) {
    if (n) root = build(0, n, [&](long long i) { return v[i]; });
  }

  long long size() const { return n; }
  bool empty() const { return n == 0; }

  /// @brief 点更新した新しいバージョンを返す。
  [[nodiscard]] SegmentTree set(long long p, const value_type& x) const {
    assert(0 <= p && p < n);
    auto res = *this;
    res.root = set_impl(root, 0, n, p, x);
    return res;
  }

  /// @brief 半開区間 [l,r) に作用を適用した新しいバージョンを返す。
  [[nodiscard]] SegmentTree apply(long long l, long long r,
                                  const action_type& f) const requires(lazy) {
    assert(0 <= l && l <= r && r <= n);
    if (l == r) return *this;
    auto res = *this;
    res.root = apply_impl(root, 0, n, l, r, f);
    return res;
  }

  [[nodiscard]] SegmentTree apply(long long p, const action_type& f) const requires(lazy) {
    assert(0 <= p && p < n);
    return apply(p, p + 1, f);
  }

  /// @brief 全区間に作用を適用した新しいバージョンを返す。償却 O(1)。
  [[nodiscard]] SegmentTree all_apply(const action_type& f) const requires(lazy) {
    return apply(0, n, f);
  }

  /// @brief 半開区間 [l,r) の順方向積。
  value_type prod(long long l, long long r) const {
    assert(0 <= l && l <= r && r <= n);
    return l == r ? Monoid::e() : prod_impl(root, 0, n, l, r, {});
  }

  value_type get(long long p) const {
    assert(0 <= p && p < n);
    return prod(p, p + 1);
  }

  value_type operator[](long long p) const { return get(p); }
  value_type all_prod() const { return n ? (*pool)[root].val : Monoid::e(); }

  /// @brief f(prod(l,r)) を満たす最大の r。f は単調、f(e()) は true。
  template <class F>
  long long max_right(long long l, F f) const {
    assert(0 <= l && l <= n);
    auto acc = Monoid::e();
    assert(f(acc));
    if (l == n) return n;
    const auto p = bound<true>(root, 0, n, l, {}, acc, f);
    return p == -1 ? n : p;
  }

  /// @brief f(prod(l,r)) を満たす最小の l。f は単調、f(e()) は true。
  template <class F>
  long long min_left(long long r, F f) const {
    assert(0 <= r && r <= n);
    auto acc = Monoid::e();
    assert(f(acc));
    if (r == 0) return 0;
    const auto p = bound<false>(root, 0, n, r, {}, acc, f);
    return p == -1 ? 0 : p;
  }
};

}  // namespace persistent_detail
