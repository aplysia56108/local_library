#pragma once

#include <algorithm>
#include <cassert>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "common/monoid.hpp"

/**
 * @brief AVL rope による完全永続の可変長列。
 * @tparam Monoid value_type, op(a,b), e() を持つモノイド。
 * @details 非可換モノイドに対応。ノードは不変で、子参照の反転フラグに
 * より reverse を実現する。異なる初期列同士や同じ列同士も merge 可能。
 * shared_ptr で到達不能ノードを自動回収する（破棄時は回収数に比例）。
 *
 * ### 計算量
 * 構築 O(N)、コピー・size・all_prod・全体反転 O(1)。
 * get/set/prod/insert/erase/split/区間反転 O(1+log N)、
 * merge O(1+log(N+M))、追加ノード数も同じオーダー。
 * モノイド演算・値のコピーを O(1) とし、既存ハンドルの破棄を除く。
 *
 * @par ユースケース
 * コピー・分割・連結・反転を繰り返す文字列や列の履歴を保存し、過去の版にもクエリしたいときに使う。
 * 操作は新しい版を返すので、元の列と分岐先を両方保持できる。固定長の点/区間更新なら永続セグメント木と使い分ける。
 */
template <class Monoid>
class PersistentSequence {
 public:
  using value_type = typename Monoid::value_type;

 private:
  struct Node;
  struct Ref {
    std::shared_ptr<const Node> ptr;
    bool rev = false;
  };
  struct Node {
    Ref left, right;
    value_type forward, backward;
    long long size, height;
  };
  Ref root;

  explicit PersistentSequence(Ref root) : root(std::move(root)) {}

  static long long count(const Ref& t) { return t.ptr ? t.ptr->size : 0; }
  static long long height(const Ref& t) { return t.ptr ? t.ptr->height : 0; }
  static Ref reversed(Ref t) {
    if (count(t) > 1) t.rev = !t.rev;
    return t;
  }

  static value_type aggregate(const Ref& t) {
    if (!t.ptr) return Monoid::e();
    return t.rev ? t.ptr->backward : t.ptr->forward;
  }

  // 論理的な左・右の参照を得る。ノード生成・変更は不要。
  static Ref child(const Ref& t, bool right) {
    const Ref& c = right != t.rev ? t.ptr->right : t.ptr->left;
    return t.rev ? reversed(c) : c;
  }

  static Ref leaf(const value_type& x) {
    return {std::make_shared<Node>(Node{{}, {}, x, x, 1, 1})};
  }

  static Ref branch(const Ref& a, const Ref& b) {
    if (!a.ptr) return b;
    if (!b.ptr) return a;
    if (count(a) > std::numeric_limits<long long>::max() - count(b))
      throw std::length_error("persistent sequence size overflow");
    return {std::make_shared<Node>(Node{
        a, b, Monoid::op(aggregate(a), aggregate(b)),
        Monoid::op(aggregate(reversed(b)), aggregate(reversed(a))),
        count(a) + count(b), std::max(height(a), height(b)) + 1})};
  }

  // a, b は平衡で、高さ差が高々 2。AVL の単回転・二重回転。
  static Ref balance(const Ref& a, const Ref& b) {
    if (height(a) > height(b) + 1) {
      const auto x = child(a, false), y = child(a, true);
      if (height(x) >= height(y)) return branch(x, branch(y, b));
      return branch(branch(x, child(y, false)), branch(child(y, true), b));
    }
    if (height(b) > height(a) + 1) {
      const auto x = child(b, false), y = child(b, true);
      if (height(y) >= height(x)) return branch(branch(a, x), y);
      return branch(branch(a, child(x, false)), branch(child(x, true), y));
    }
    return branch(a, b);
  }

  static Ref join(const Ref& a, const Ref& b) {
    if (!a.ptr) return b;
    if (!b.ptr) return a;
    if (height(a) > height(b) + 1)
      return balance(child(a, false), join(child(a, true), b));
    if (height(b) > height(a) + 1)
      return balance(join(a, child(b, false)), child(b, true));
    return branch(a, b);
  }

  static std::pair<Ref, Ref> split_impl(const Ref& t, long long p) {
    if (p == 0) return {{}, t};
    if (p == count(t)) return {t, {}};
    const auto a = child(t, false), b = child(t, true);
    const auto m = count(a);
    if (p < m) {
      auto [x, y] = split_impl(a, p);
      return {x, join(y, b)};
    }
    auto [x, y] = split_impl(b, p - m);
    return {join(a, x), y};
  }

  template <class F>
  static Ref build(long long l, long long r, const F& f) {
    if (l == r) return {};
    if (r - l == 1) return leaf(f(l));
    const auto m = l + (r - l) / 2;
    return branch(build(l, m, f), build(m, r, f));
  }

  static Ref set_impl(const Ref& t, long long p, const value_type& x) {
    if (count(t) == 1) return leaf(x);
    const auto a = child(t, false), b = child(t, true);
    const auto m = count(a);
    if (p < m) return branch(set_impl(a, p, x), b);
    return branch(a, set_impl(b, p - m, x));
  }

  static value_type prod_impl(const Ref& t, long long l, long long r) {
    if (l == r) return Monoid::e();
    if (l == 0 && r == count(t)) return aggregate(t);
    const auto a = child(t, false), b = child(t, true);
    const auto m = count(a);
    if (r <= m) return prod_impl(a, l, r);
    if (l >= m) return prod_impl(b, l - m, r - m);
    return Monoid::op(prod_impl(a, l, m), prod_impl(b, 0, r - m));
  }

 public:
  PersistentSequence() = default;
  explicit PersistentSequence(long long n, const value_type& x = Monoid::e()) {
    assert(n >= 0);
    root = build(0, n, [&](long long) { return x; });
  }
  explicit PersistentSequence(const std::vector<value_type>& v)
      : root(build(0, v.size(), [&](long long i) { return v[i]; })) {}

  long long size() const { return count(root); }
  bool empty() const { return size() == 0; }

  /// @brief p 番目の値を取得する。
  value_type get(long long p) const {
    assert(0 <= p && p < size());
    return prod_impl(root, p, p + 1);
  }

  value_type operator[](long long p) const { return get(p); }

  /// @brief 半開区間 [l,r) の順方向・逆方向積。
  value_type prod(long long l, long long r) const {
    assert(0 <= l && l <= r && r <= size());
    return prod_impl(root, l, r);
  }

  value_type reverse_prod(long long l, long long r) const {
    assert(0 <= l && l <= r && r <= size());
    return prod_impl(reversed(root), size() - r, size() - l);
  }

  value_type all_prod() const { return aggregate(root); }
  value_type all_reverse_prod() const { return aggregate(reversed(root)); }

  /// @brief 点更新した新バージョンを返す。
  [[nodiscard]] PersistentSequence set(long long p, const value_type& x) const {
    assert(0 <= p && p < size());
    return PersistentSequence(set_impl(root, p, x));
  }

  /// @brief [0,p), [p,size()) に分割して返す。
  [[nodiscard]] std::pair<PersistentSequence, PersistentSequence> split(long long p) const {
    assert(0 <= p && p <= size());
    auto [a, b] = split_impl(root, p);
    return {PersistentSequence(std::move(a)), PersistentSequence(std::move(b))};
  }

  /// @brief 自分の末尾に other を結合した新バージョンを返す。
  [[nodiscard]] PersistentSequence merge(const PersistentSequence& other) const {
    return PersistentSequence(join(root, other.root));
  }

  /// @brief p の直前に x を挿入した新バージョンを返す。
  [[nodiscard]] PersistentSequence insert(long long p, const value_type& x) const {
    assert(0 <= p && p <= size());
    auto [a, b] = split_impl(root, p);
    return PersistentSequence(join(join(a, leaf(x)), b));
  }

  /// @brief p 番目を削除した新バージョンを返す。
  [[nodiscard]] PersistentSequence erase(long long p) const {
    assert(0 <= p && p < size());
    auto [a, bc] = split_impl(root, p);
    auto [b, c] = split_impl(bc, 1);
    return PersistentSequence(join(a, c));
  }

  /// @brief 全体反転した新バージョンを返す。O(1)。
  [[nodiscard]] PersistentSequence reverse() const {
    return PersistentSequence(reversed(root));
  }

  /// @brief 半開区間 [l,r) を反転した新バージョンを返す。
  [[nodiscard]] PersistentSequence reverse(long long l, long long r) const {
    assert(0 <= l && l <= r && r <= size());
    if (r - l <= 1) return *this;
    if (l == 0 && r == size()) return reverse();
    auto [a, bc] = split_impl(root, l);
    auto [b, c] = split_impl(bc, r - l);
    return PersistentSequence(join(join(a, reversed(b)), c));
  }
};

template <class T, auto Op, auto E>
using PersistentSequenceWithOp = PersistentSequence<Monoid<T, Op, E>>;

using PersistentSumSequence = PersistentSequence<SumMonoid>;
