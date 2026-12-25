#pragma once

#include <algorithm>
#include <array>
#include <limits>
#include <cassert>
#include <concepts>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>
#include <iostream>

#include "data-structure/btree/components/bplustree-node.hpp"
#include "data-structure/btree/components/bplustree-node-access.hpp"
#include "data-structure/btree/components/bplustree-iterator.hpp"
#include "data-structure/btree/components/bplustree-setter.hpp"
#include "data-structure/btree/components/bplustree-node-pools.hpp"

namespace Bplustree {

/**
 * @brief 位置指定の B+tree 共通基盤。1要素を1 Leaf として保持する。
 * @tparam Traits 要素型、ノード型、内部ノード容量、追加メタデータを定義する型。
 * @details
 * root_ が指す ID 木と、オブジェクト固有の前後2個の番兵 Leaf を所有する。
 * 番兵 ID は構造変更・swap・reverse 後も固定される。実要素の Leaf ID は
 * 要素自体が erase / clear / assign / rebuild されるまで維持される。
 * Iterator は読み取り専用で、要素の更新は set / Setter を介して行う。
 *
 * ### 計算量
 * 位置探索・点更新・構造操作は概ね O(NodeCapacity * 木の高さ)。
 * 全体反転は通常 O(1)（番兵交換時にメタデータを更新する Traits は別）。
 */
template <class Traits>
class Base {
 public:
  using traits_type = Traits;
  using value_type = typename Traits::T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using const_iterator = Iterator<Traits, Base, true>;
  using iterator = Iterator<Traits, Base, false>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using setter_type = Setter<Base>;
  using Pools = NodePools<Traits>;
  using Epoch = IteratorEpoch<Traits>;
  using id_type = typename Pools::id_type;
  static constexpr id_type null_id = Pools::null_id;

 protected:
  using T = value_type;
  using Node = typename Traits::Node;
  using Leaf = typename Traits::Leaf;
  using Access = NodeAccess<Traits>;
  static constexpr size_type NodeCap = Traits::kNodeCapacity;
  static_assert(4 <= NodeCap && NodeCap <= 255,
                "B+tree node capacity must be between 4 and 255");

  // root_ の木と自身の2個の番兵 Leaf ID を所有する。
  // Pool 自体は同じ Traits の木で共有し、Iterator は所有権を持たない。
  id_type root_ = null_id;
  const id_type bbegin_, end_;

  static Leaf& get_leaf(const id_type& id) {
    return Pools::leaves()[id];
  }
  static Node& get_node(const id_type& id) {
    return Access::get(id);
  }
  /**
   * @brief 単一の構造変更で発生し得る 内部ノードの追加確保を先行して行う。
   * @details 各階層で最大1個の分割ノードと、新しい根1個を見込む。
   * 参照取得前に呼び出し、その操作中に Pool が再確保されないようにする。
   * ### 計算量
   * 容量が足りる場合 O(1)、再確保時は Pool の格納要素数に比例する。
   */
  static void reserve_for_insert(id_type root, size_type leaves_needed = 0) {
    const size_type height = static_cast<size_type>(get_node(root).level) + 1;
    Pools::reserve_for_operation(leaves_needed, 1, height + 1);
  }

  /**
   * @brief 分割・結合の複合操作に必要な 内部ノード容量を確保する。
   * @details divide と unite が複数回連続するため、各階層に
   * 複数の新規ノードを許容する保守的な上限を使用する。
   */
  static void reserve_for_restructure(id_type root, size_type leaves_needed = 0) {
    const size_type height = static_cast<size_type>(get_node(root).level) + 1;
    // 高さ h の木を2回分割して再結合するケースを含め、各階層で
    // 新しい右側部分木が複数作られることを見込む。
    const size_type buffer = 8 * (height + 2);
    Pools::reserve_for_operation(leaves_needed, buffer, buffer);
  }

  static T init_value() {
    if constexpr (requires { Traits::identity(); })
      return Traits::identity();
    else
      return T{};
  };

  template <bool IsConst>
  static id_type get_id(const Iterator<Traits, Base, IsConst>& it) {
    return it.leaf_id_;
  }

  id_type& bbegin_pos() {
    return get_leaf(bbegin_).get_parent().children[get_leaf(bbegin_).position];
  }

  id_type& end_pos() {
    return get_leaf(end_).get_parent().children[get_leaf(end_).position];
  }

  /**
   * @brief 2個の Leaf の所属位置を交換する。Leaf ID 自体は変えない。
   * @details 親の children と各 Leaf の parent / position を同時に交換する。
   * Traits::refresh_on_leaf_swap が true なら、交換した両経路の
   * refresh_metadata を祖先まで再計算する（Set の min_leaf_id など）。
   */
  static void swap_end(id_type x_id, id_type y_id) {
    using std::swap;
    auto& x = get_leaf(x_id);
    auto& y = get_leaf(y_id);
    swap(x.get_parent().children[x.position],
         y.get_parent().children[y.position]);
    swap(x.parent, y.parent);
    swap(x.position, y.position);

    // Set が保持する先頭 Leaf ID のキャッシュを、交換した両経路で更新する。
    // Vector / Segtree ではコンパイル時に処理を除外する。
    if constexpr (requires { Traits::refresh_on_leaf_swap; }) {
      if constexpr (Traits::refresh_on_leaf_swap) {
        const id_type x_parent = x.parent;
        const id_type y_parent = y.parent;
        refresh_recursive(x_parent);
        if (x_parent != y_parent) refresh_recursive(y_parent);
      }
    }
  };

  /** @brief 自身の固定番兵 ID を再利用し、実要素を全て破棄して空の木にする。 */
  void init() {
    if (get_leaf(bbegin_).parent != null_id) bbegin_pos() = null_id;
    if (get_leaf(end_).parent != null_id) end_pos() = null_id;
    Pools::reserve_for_operation(0, 1, 0);
    const id_type new_root = make_new_root(bbegin_, end_);
    Pools::recycle(root_);
    root_ = new_root;
    Epoch::invalidate_all();
  }

  /** @brief 子が1つだけの根を縮め、古い内部ノード を回収する。 */
  static void cut_root(id_type& root) {
    if (Pools::is_bottom(root)) return;
    auto level = Pools::template get<NodeType::Upper>(root).level;
    for (; level > 0; --level) {
      auto& node = Pools::template get<NodeType::Upper>(root);
      assert(node.level == level);
      if (node.count != 1) break;
      node.materialize();
      const id_type child = node.children[0];
      Pools::template recycle<false>(root);
      root = child;
      // 切り離した子を根にする。level から型が分かっている。
      auto reset_parent = [](auto& next) {
        next.parent = null_id;
        next.position = 0;
      };
      if (level == 1)
        reset_parent(Pools::template get<NodeType::Bottom>(root));
      else
        reset_parent(Pools::template get<NodeType::Upper>(root));
    }
  }

  /**
   * @brief 固定番兵を残し、values をコピーした新しい木を一括構築する。
   * @details 旧要素の Leaf ID は回収する。values は内部の一時バッファ。
   * ### 計算量
   * O(新要素数 + 回収する旧ノード数)（ノード容量を定数とみなす）。
   */
  void build(std::vector<T>& values) {
    if (values.empty()) return init();

    bbegin_pos() = null_id;
    end_pos() = null_id;
    Pools::recycle(root_);

    // 一括構築中のノード生成は、既存ノードの参照を保持する前に確保する。
    // 最下層は ceil((N+2)/(NodeCap-1)) 個、上位層はその等比級数。
    const size_type leaf_count = values.size() + 2;
    const size_type fanout = NodeCap - 1;
    size_type remaining = (leaf_count + fanout - 1) / fanout;
    size_type bottom_count = remaining;
    size_type upper_count = 0;
    while (remaining > 1) {
      remaining = (remaining + fanout - 1) / fanout;
      upper_count += remaining;
    }
    Pools::reserve_for_operation(values.size(), bottom_count, upper_count);

    constexpr size_type MaxCount = NodeCap - 1;

    std::vector<id_type> nodes;
    nodes.reserve(values.size() + 2);
    nodes.push_back(bbegin_);
    for (const auto& value : values) nodes.push_back(Pools::make_leaf(value));
    nodes.push_back(end_);

    pos_type current_level = 0;
    while (nodes.size() > 1) {
      std::vector<id_type> next;
      next.reserve((nodes.size() + MaxCount - 1) / MaxCount);
      for (size_type i = 0; i < nodes.size();) {
        const id_type parent_id = current_level == 0
                                      ? Pools::make_bottom()
                                      : Pools::make_upper(current_level);
        Access::with(parent_id, [&](auto& parent) {
          while (parent.count < MaxCount && i < nodes.size())
            parent.template move_child<true, false>(parent.count, nodes[i++],
                                                    parent_id);
          parent.refresh();
        });
        next.push_back(parent_id);
      }
      nodes = std::move(next);
      ++current_level;
    }
    const id_type new_root = nodes[0];
    root_ = new_root;
    Epoch::invalidate_all();
  }

  static id_type make_new_root(id_type left, id_type right,
                               pos_type level = 0) {
    const id_type parent_id =
        level == 0 ? Pools::make_bottom() : Pools::make_upper(level);
    Access::with(parent_id, [&](auto& node) {
      node.template move_child<true, false>(0, left, parent_id);
      node.template move_child<true, false>(1, right, parent_id);
      node.refresh();
    });
    return parent_id;
  }

  template <class N>
  static void materialize_path_node(N& node) {
    if (node.parent != null_id) materialize_path_node(node.get_parent());
    node.materialize();
  }

  static void materialize_path(id_type node_id) {
    Access::with(node_id, [](auto& node) { materialize_path_node(node); });
  }

  /** @brief 下位の構造変更に伴う要素数の増減を祖先へ伝える。 */
  static void add_size_delta(Node& node, difference_type delta) {
    if (delta == 0) return;
    if (delta > 0) {
      node.size += static_cast<size_type>(delta);
    } else {
      const size_type removed = static_cast<size_type>(-delta);
      assert(node.size >= removed);
      node.size -= removed;
    }

    if (node.parent != null_id)
      Pools::template get<NodeType::Upper>(node.parent).sizes[node.position] =
          node.size;
  }

  static difference_type size_delta(size_type before, size_type after) {
    return after >= before ? static_cast<difference_type>(after - before)
                           : -static_cast<difference_type>(before - after);
  }

  /**
   * @brief node_id から根までサイズ差分と派生メタデータを反映する。
   * @details delta==0 ならサイズは変えず refresh_metadata のみ再計算する。
   */
  template <class N>
  static void refresh_recursive_node(N& node, difference_type delta) {
    if (delta >= 0) {
      node.size += static_cast<size_type>(delta);
    } else {
      const size_type removed = static_cast<size_type>(-delta);
      assert(node.size >= removed);
      node.size -= removed;
    }
    node.refresh();
    if (node.parent != null_id) {
      auto& parent = node.get_parent();
      if (delta != 0) parent.sizes[node.position] = node.size;
      refresh_recursive_node(parent, delta);
    }
  }

  static void refresh_recursive(id_type node_id, difference_type delta = 0) {
    Access::with(node_id, [&](auto& node) {
      refresh_recursive_node(node, delta);
    });
  }

  template <class N>
  static id_type insert_recursive_node(N& parent, pos_type index,
                                       id_type child, difference_type delta) {
    const size_type old_size = parent.size;
    add_size_delta(parent, delta);
    if (child != null_id) {
      if (parent.insert(child, index)) {
        const id_type right_id = parent.template split<true>(Traits::kNodeHalf);
        parent.sync_parent();
        if (parent.parent != null_id)
          return insert_recursive_node(parent.get_parent(), parent.position + 1,
                                       right_id, size_delta(old_size, parent.size));
        return right_id;
      }
      parent.sync_parent();
    } else {
      parent.refresh();
    }
    if (parent.parent != null_id)
      refresh_recursive_node(parent.get_parent(), size_delta(old_size, parent.size));
    return null_id;
  }

  static id_type insert_recursive(id_type parent_id, pos_type index,
                                  id_type child = null_id,
                                  difference_type delta = 0) {
    if (parent_id == null_id) return null_id;
    return Access::with(parent_id, [&](auto& parent) {
      return insert_recursive_node(parent, index, child, delta);
    });
  }

  /** @brief 左端 / 右端の 内部ノード経路を取得し、反転・Lazy を伝搬する。 */
  struct EndNodes {
    // level は pos_type。最大 level + 1 個の内部ノードを保持する。
    std::array<id_type, std::size_t{std::numeric_limits<pos_type>::max()} + 1> ids;
    std::size_t count = 0;
    void push_back(id_type id) {
      assert(count < ids.size());
      ids[count++] = id;
    }
    const id_type* begin() const { return ids.data(); }
    const id_type* end() const { return ids.data() + count; }
  };

  template <bool Left>
  static EndNodes end_nodes(id_type root) {
    EndNodes nodes;
    id_type id = root;
    if (!Pools::is_bottom(id)) {
      auto level = Pools::template get<NodeType::Upper>(id).level;
      for (; level > 0; --level) {
        auto& node = Pools::template get<NodeType::Upper>(id);
        assert(node.level == level);
        nodes.push_back(id);
        node.materialize();
        id = node.children[Left ? 0 : node.count - 1];
      }
    }
    nodes.push_back(id);
    Pools::template get<NodeType::Bottom>(id).materialize();
    return nodes;
  }

  static void cut_zero_node(id_type& root) {
    for (bool left : {true, false}) {
      id_type id = root;
      auto materialize = [&](auto& node) {
        node.materialize();
        if (node.size != 0 || node.parent == null_id) return false;
        erase(node.parent, node.position, root);
        return true;
      };
      bool erased = false;
      if (!Pools::is_bottom(id)) {
        auto level = Pools::template get<NodeType::Upper>(id).level;
        for (; level > 0; --level) {
          auto& node = Pools::template get<NodeType::Upper>(id);
          assert(node.level == level);
          if (materialize(node)) {
            erased = true;
            break;
          }
          id = node.children[left ? 0 : node.count - 1];
        }
      }
      if (!erased)
        materialize(Pools::template get<NodeType::Bottom>(id));
    }
  }

  static void insert(id_type parent_id, pos_type index, id_type child,
                     id_type& root) {
    const id_type right_id = insert_recursive(parent_id, index, child);
    if (right_id != null_id) {
      const pos_type level = get_node(right_id).level + 1;
      root = make_new_root(root, right_id, level);
    }
  }

  template <class N>
  static void erase_recursive_node(N& parent, pos_type index,
                                   difference_type delta) {
    const size_type old_size = parent.size;
    const id_type upper = parent.parent;
    const pos_type upper_pos = parent.position;
    add_size_delta(parent, delta);
    const bool empty = parent.erase(index);
    const difference_type change = size_delta(old_size, parent.size);
    if (upper == null_id) return;
    auto& ancestor = Pools::template get<NodeType::Upper>(upper);
    if (empty)
      erase_recursive_node(ancestor, upper_pos, change);
    else
      refresh_recursive_node(ancestor, change);
  }

  static void erase_recursive(id_type parent_id, pos_type index,
                              difference_type delta = 0) {
    Access::with(parent_id, [&](auto& parent) {
      erase_recursive_node(parent, index, delta);
    });
  }

  static void erase(id_type parent_id, pos_type index, id_type& root) {
    erase_recursive(parent_id, index);
    cut_root(root);
  }

  /**
   * @brief 指定 Leaf の直前で木を左右に分割し、右側の根 ID を返す。
   * @details 中間の空の内部ノードは、端の経路を ID でたどって除去・統合する。
   */
  static id_type divide(id_type& root, id_type leaf_id) {
    auto& leaf = get_leaf(leaf_id);
    materialize_path(leaf.parent);
    id_type parent_id = leaf.parent;
    pos_type position = leaf.position;
    id_type right = null_id;
    size_type removed_from_boundary = 0;
    while (parent_id != null_id) {
      // 下位で分離した右半分は、上位のsizeにはまだ含まれている。
      // syncせずに済むよう、上位をsplitする前に差し引く。
      Access::with(parent_id, [&](auto& parent) {
        assert(parent.size >= removed_from_boundary);
        parent.size -= removed_from_boundary;
        const id_type next = parent.template split<true>(position);
        parent.sync_parent();
        Access::with(next, [&](auto& next_node) {
          if (right != null_id) {
            if (get_node(right).count)
              next_node.insert(right, 0);
            else
              Pools::recycle(right);
          }
          removed_from_boundary = next_node.size;
        });
        right = next;
        position = parent.position + 1;
        parent_id = parent.parent;
      });
    }
    cut_root(root);
    cut_zero_node(root);
    for (id_type id : end_nodes<false>(root)) Access::integrate(id);
    cut_root(right);
    cut_zero_node(right);
    for (id_type id : end_nodes<true>(right)) Access::integrate(id);
    return right;
  }

  static id_type unite(id_type left_id, id_type right_id) {
    auto& left = get_node(left_id);
    auto& right = get_node(right_id);
    if (right.size == 0) {
      Pools::recycle(right_id);
      return left_id;
    }
    if (left.size == 0) {
      Pools::recycle(left_id);
      return right_id;
    }
    const auto left_nodes = end_nodes<false>(left_id);
    const auto right_nodes = end_nodes<true>(right_id);
    auto integrate = [&] {
      for (id_type id : left_nodes) Access::integrate(id);
      for (id_type id : right_nodes) Access::integrate(id);
    };
    if (left.level == right.level) {
      id_type root = make_new_root(left_id, right_id, left.level + 1);
      integrate();
      cut_root(root);
      return root;
    }
    const bool to_left = left.level < right.level;
    id_type& taller = to_left ? right_id : left_id;
    const id_type shorter = to_left ? left_id : right_id;
    const pos_type target_level = get_node(shorter).level + 1;
    id_type target_id = taller;
    for (auto level = Pools::template get<NodeType::Upper>(target_id).level;
         ; --level) {
      auto& target = Pools::template get<NodeType::Upper>(target_id);
      assert(target.level == level);
      target.materialize();
      if (level == target_level) {
        const id_type split_id = insert_recursive_node(
            target, to_left ? 0 : target.count, shorter, 0);
        if (split_id != null_id)
          taller = make_new_root(taller, split_id, get_node(split_id).level + 1);
        break;
      }
      target_id = target.children[to_left ? 0 : target.count - 1];
    }
    integrate();
    return taller;
  }

  template <bool WithLazy = false>
  id_type locate(size_type index) const {
    assert(index <= size());
    ++index;
    return Access::template locate<WithLazy>(root_, index);
  }

  /** @brief locate で検証した position / value epoch を iterator に引き継ぐ。
   */
  template <bool WithLazy = false>
  iterator locate_iterator(size_type index) const {
    return iterator{locate<WithLazy>(index),
                    WithLazy ? iterator::Validation::Value
                             : iterator::Validation::Position};
  }

  static iterator mutable_iterator(const const_iterator& it) {
    return iterator{it.leaf_id_};
  }

 public:
  Base()
      : bbegin_(Pools::make_leaf(init_value())),
        end_(Pools::make_leaf(init_value())) {
    init();
  }
  ~Base() {
    Pools::recycle(root_);
  }
  template <std::input_iterator InputIt>
  Base(InputIt first, InputIt last) : Base() {
    assign(first, last);
  }
  explicit Base(size_type count) : Base(count, T{}) {}
  Base(size_type count, const T& value) : Base() {
    assign(count, value);
  }
  Base(std::initializer_list<T> values) : Base(values.begin(), values.end()) {}
  Base(const Base& other) : Base(other.begin(), other.end()) {}
  /** @brief 空の Base と交換して構築する。移動元は空になる。 */
  Base(Base&& other) : Base() {
    swap(*this, other);
  }
  Base& operator=(const Base& other) {
    if (this != &other) {
      Base copy(other);
      swap(*this, copy);
    }
    return *this;
  }
  /**
   * @brief 木の内容を other と交換してムーブ代入する。
   * @details 移動元 other は空になるとは限らず、代入先の旧要素を持つ。
   * 番兵 ID は各オブジェクトに固定されたまま保持される。
   */
  Base& operator=(Base&& other) noexcept {
    if (this != &other) swap(*this, other);
    return *this;
  }
  /**
   * @brief 実要素の木を交換し、各オブジェクトの固定番兵を移動先へ配置する。
   * @details 旧要素の iterator は Leaf ID を維持し、交換先の木に所属する。
   */
  friend void swap(Base& left, Base& right) noexcept {
    using std::swap;
    swap(left.root_, right.root_);
    swap_end(left.bbegin_, right.bbegin_);
    swap_end(left.end_, right.end_);
    Epoch::invalidate_all();
  }
  template <std::input_iterator InputIt>
  void assign(InputIt first, InputIt last) {
    std::vector<T> values;
    for (; first != last; ++first) values.push_back(*first);
    build(values);
  }
  void assign(size_type count, const T& value = T{}) {
    std::vector<T> values(count, value);
    build(values);
  }
  size_type size() const noexcept {
    return get_node(root_).size - 2;
  }
  bool empty() const noexcept {
    return size() == 0;
  }
  /** @brief index 番目の実要素（index==size() の場合は end）への iterator。 */
  iterator nth(size_type index) const {
    return locate_iterator(index);
  }
  /** @brief 先頭の直前にある固定番兵の iterator。逆方向への移動は範囲外。 */
  iterator bbegin() const {
    return iterator{bbegin_};
  }
  iterator begin() const {
    return ++bbegin();
  }
  /** @brief 末尾の直後にある固定番兵の iterator。 */
  iterator end() const {
    return iterator{end_};
  }
  const_iterator cbegin() const {
    return begin();
  }
  const_iterator cend() const {
    return end();
  }
  reverse_iterator rbegin() const {
    return reverse_iterator(end());
  }
  reverse_iterator rend() const {
    return reverse_iterator(begin());
  }
  const_reverse_iterator crbegin() const {
    return rbegin();
  }
  const_reverse_iterator crend() const {
    return rend();
  }
  /**
   * @brief index 番目の値を読み取る。必要な反転 / 遅延作用を先に確定する。
   * @details 返した参照は Pool の再確保や当該 Leaf の解放により無効になり得る。
   * ### 計算量
   * O(NodeCapacity * 木の高さ)。
   */
  const T& get(size_type index) const {
    // 探索中に未伝搬のreverse/lazyを実体化し、そのLeafを直接参照する。
    // 一時Iteratorの生成と参照時の根への再走査を省略する。
    return get_leaf(locate<true>(index)).get();
  }
  const T& operator[](size_type index) const {
    return get(index);
  }
  const T& front() const {
    return get(0);
  }
  const T& back() const {
    return get(size() - 1);
  }
  /** @brief index 番目を更新する Setter を返す（読み取り用参照とは異なる）。 */
  setter_type operator()(size_type index) {
    return {locate_iterator(index)};
  }

  void set(size_type index, const T& value) {
    nth(index).set(value);
  }

  iterator insert(size_type index, const T& value) {
    return insert(locate_iterator<true>(index), value);
  }
  /**
   * @brief pos の直前に1要素挿入し、新 Leaf を指す iterator を返す。
   * @details 構造変更後も既存の実要素 iterator は Leaf ID を追跡する。
   */
  iterator insert(iterator pos, const T& value) {
    auto& leaf = get_leaf(pos.leaf_id_);
    materialize_path(leaf.parent);
    const id_type parent = leaf.parent;
    const pos_type position = leaf.position;
    const T saved_value = value;
    reserve_for_insert(root_, 1);
    const id_type child = Pools::make_leaf(saved_value);
    insert(parent, position, child, root_);
    Epoch::invalidate_all();
    return iterator{child};
  }

  void push_back(const T& value) {
    insert(end(), value);
  }

  void push_front(const T& value) {
    insert(begin(), value);
  }

  iterator erase(size_type index) {
    return erase(locate_iterator(index));
  }

  // 非 Lazy の集約木だけ noinline とする既存の性能対策を維持する。
  /**
   * @brief pos の実要素を削除し、その次の iterator を返す。
   * @details 削除した Leaf ID を指す iterator は失効する。
   */
  static constexpr bool erase_noinline = [] {
    if constexpr (requires { typename Traits::Monoid; Traits::lazy; })
      return !Traits::lazy;
    else
      return false;
  }();

  [[gnu::noinline]] iterator erase(iterator pos) requires (erase_noinline) {
    iterator res = pos + 1;
    auto& leaf = get_leaf(pos.leaf_id_);
    materialize_path(leaf.parent);
    id_type parent = leaf.parent;
    pos_type position = leaf.position;
    erase(parent, position, root_);
    Epoch::invalidate_all();
    return res;
  }

  iterator erase(iterator pos) requires (!erase_noinline) {
    iterator res = pos + 1;
    auto& leaf = get_leaf(pos.leaf_id_);
    materialize_path(leaf.parent);
    id_type parent = leaf.parent;
    pos_type position = leaf.position;
    erase(parent, position, root_);
    Epoch::invalidate_all();
    return res;
  }

  iterator erase(size_type first, size_type last) {
    assert(first <= last && last <= size());
    return erase(nth(first), nth(last));
  }
  /**
   * @brief 半開区間 [first,last) を削除し、削除直後の iterator を返す。
   * ### 計算量
   * O(NodeCapacity * 木の高さ + 回収するノード数)（Pool 再確保を除く）。
   */
  iterator erase(iterator first, iterator last) {
    if (first == last) return last;
    reserve_for_restructure(root_);
    const id_type right = divide(root_, last.leaf_id_);
    const id_type removed = divide(root_, first.leaf_id_);
    root_ = unite(root_, right);
    Pools::recycle(removed);
    Epoch::invalidate_all();
    return last;
  }
  void pop_back() {
    assert(!empty());
    erase(size() - 1);
  }
  void pop_front() {
    erase(0);
  }
  /** @brief 全実要素を削除する。番兵は再利用し、旧要素の iterator は失効する。
   */
  void clear() {
    init();
  }
  void resize(size_type count, const T& value = T{}) {
    if (empty()) return assign(count, value);
    if (count < size()) erase(count, size());
    if (size() < count) {
      const T saved_value = value;
      while (size() < count) push_back(saved_value);
    }
  }
  /**
   * @brief 現在の要素を一括構築し直す。
   * @details 実要素 Leaf ID を作り直すため、保持済み実要素 iterator
   * は失効する。
   */
  void rebuild() {
    assign(begin(), end());
  }
  iterator find(const T& value) const {
    return std::find(begin(), end(), value);
  }
  size_type count(const T& value) const {
    return std::count(begin(), end(), value);
  }
  bool contains(const T& value) const {
    return find(value) != end();
  }
  /**
   * @brief index 以降の実要素を新しい木に移し、右側の木を返す。
   * @param index 番兵を除いた0-indexedの分割位置（0 <= index <= size()）。
   * @details 自身には [0,index)、返り値には [index,size()) が残る。
   * 実要素の Leaf はコピーせず、ID と既存 iterator の同一性を維持する。
   * 各オブジェクトの番兵 ID は分割前後で変わらない。
   * ### 計算量
   * O(NodeCapacity * 木の高さ)。
   */
  Base split(size_type index) {
    return split(nth(index));
  }
  /** @brief pos 以降の実要素を分割する。pos は自身の [begin(),end()]。 */
  Base split(iterator pos) {
    Base right;
    if (pos == end()) return right;
    if (pos == begin()) {
      swap(*this, right);
      return right;
    }
    reserve_for_restructure(root_);
    const id_type old_right_root = right.root_;
    right.root_ = divide(root_, pos.leaf_id_);
    get_node(old_right_root).count = 0;
    Pools::recycle(old_right_root);
    {
      const id_type end_leaf = Access::locate(root_, get_node(root_).size - 1);
      const id_type end_parent = get_leaf(end_leaf).parent;
      insert(end_parent, get_node(end_parent).count, right.end_, root_);
    }
    {
      const id_type bbegin_leaf = Access::locate(right.root_, 0);
      const id_type bbegin_parent = get_leaf(bbegin_leaf).parent;
      insert(bbegin_parent, 0, right.bbegin_, right.root_);
    }
    swap_end(end_, right.end_);
    Epoch::invalidate_all();
    return right;
  }

  /**
   * @brief right の実要素を自身の末尾に連結し、right を空にする。
   * @details 重複判定・ソートは行わない。両木の各番兵 Leaf ID を固定したまま
   * 実要素をつなぎ替える。Set の場合は順序関係の前提を派生側で確認する。
   * ### 計算量
   * O(NodeCapacity * 木の高さ)。
   */
  void merge(Base& right) {
    assert(this != &right);
    if (right.empty()) return;
    if (empty()) {
      swap(*this, right);
      return;
    }
    reserve_for_restructure(get_node(root_).level >= get_node(right.root_).level
                                ? root_ : right.root_);
    root_ = unite(root_, right.root_);
    swap_end(end_, right.end_);
    for (auto end : {right.end_, right.bbegin_}) {
      auto& leaf = get_leaf(end);
      leaf.get_parent().children[leaf.position] = null_id;
      erase(leaf.parent, leaf.position, root_);
      leaf.parent = null_id;
    }
    right.root_ = null_id;
    right.init();  // init()で共有epochを更新する。
  }

  /**
   * @brief 全実要素を反転する。番兵 ID は固定したまま位置だけ交換する。
   * @details 通常は O(1)。Traits::refresh_on_leaf_swap が有効なら
   * 番兵の祖先のメタデータ更新で O(木の高さ) が加わる。
   */
  void reverse() {
    Access::push_reverse(root_);
    swap_end(bbegin_, end_);
    Epoch::invalidate_position();
  }
  /** @brief 半開区間 [first,last) を反転する。通常 O(NodeCapacity * 木の高さ)。
   */
  void reverse(size_type first, size_type last) {
    assert(first <= last && last <= size());
    if (last - first < 2) return;
    if (first == 0 && last == size()) return reverse();
    reverse(nth(first), nth(last));
  }
  /** @brief iterator で指定した半開区間 [first,last) を反転する。 */
  void reverse(iterator first, iterator last) {
    if (first == last) return;
    reserve_for_restructure(root_);
    auto right = divide(root_, last.leaf_id_);
    auto middle = divide(root_, first.leaf_id_);
    Access::push_reverse(middle);
    root_ = unite(root_, middle);
    root_ = unite(root_, right);
    // 部分反転はsplit/mergeでLazy経路も再構成するため両方を無効化。
    Epoch::invalidate_all();
  }
};
}  // namespace Bplustree
