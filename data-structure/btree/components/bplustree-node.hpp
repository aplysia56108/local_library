#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

#include "data-structure/btree/components/bplustree-node-pools.hpp"

namespace Bplustree {

using pos_type = std::uint8_t;

template <class Traits>
struct NodeBase;
template <class Traits>
struct Leaf;
template <class Traits>
struct Node;
template <class Traits>
struct UpperNode;
template <class Traits>
struct BottomNode;
template <class Traits, class Derived, bool IsBottom>
struct NodeCRTP;

/**
 * @brief 位置操作だけを行う基本 Traits。遅延作用・独自集約値を持たない。
 * @tparam value_type 実要素の型。
 * @tparam Capacity Internal の子 ID 配列容量（3～255）。
 */
// using value_type = long long;
// constexpr std::size_t Capacity = 32;
template <class value_type, std::size_t Capacity = 32>
struct Traits {
  static_assert(3 <= Capacity && Capacity <= 255);
  using T = value_type;
  static constexpr bool lazy = false;
  static constexpr pos_type kNodeCapacity = Capacity;
  static constexpr pos_type kNodeHalf = Capacity / 2;
  using NodeBase = Bplustree::NodeBase<Traits>;
  using Leaf = Bplustree::Leaf<Traits>;
  using Node = Bplustree::Node<Traits>;
  using UpperNode = Bplustree::UpperNode<Traits>;
  using BottomNode = Bplustree::BottomNode<Traits>;
  using UpperCRTP = Bplustree::NodeCRTP<Traits, UpperNode, false>;
  using BottomCRTP = Bplustree::NodeCRTP<Traits, BottomNode, true>;
};

/**
 * @brief Leaf / Internal に共通の親 Internal ID と親内の位置。
 * @details Leaf / Internal は異なる Pool の ID 空間を使用する。
 * Pool の再確保では ID は変わらないが、ノードへの参照・ポインタは
 * 無効になり得る。id() / Pool::index() による逆引きは生存中の参照だけに使う。
 */
template <class Traits>
struct NodeBase {
  using Pools = NodePools<Traits>;
  using id_type = typename Pools::id_type;
  static constexpr id_type null_id = Pools::null_id;

  id_type parent = null_id;
  pos_type position = 0;
};

/**
 * @brief 1実要素、または前後番兵を表す Leaf。
 * @details 位置や親が変わっても Leaf の Pool ID は変わらない。
 * ただし削除された ID は再利用され得るため、削除後の iterator は無効。
 */
template <class Traits>
struct Leaf : Traits::NodeBase {
  using T = typename Traits::T;
  using NB = typename Traits::NodeBase;
  using Parent = Traits::BottomNode;
  using Pools = NodePools<Traits>;

  static constexpr std::size_t size = 1;
  static constexpr pos_type count = 1;

 private:
  T value;

 public:
  explicit Leaf(const T& v) : NB(), value(v) {}

  void set(const T& v) {
    value = v;
  }
  const T& get() const {
    return value;
  }
  T& get() {
    return value;
  }
  Parent& get_parent() {
    return Pools::template get<NodeType::Bottom>(this->parent);
  }
};

/**
 * @brief 子 ID・部分木サイズ・反転フラグを保持する内部ノード。
 * @details level==0 では Leaf ID、level>0 では Internal ID を子とする。
 * 論理的に有効な子は children[0,count) だけで、残りは未規定。
 * 通常 count<NodeCap。挿入直後のみ count==NodeCap が一時的に許される。
 * 子の移動は ID を付け替えるだけで、Leaf の実体はコピーしない。
 */
template <class Traits>
struct Node : Traits::NodeBase {
  using pos_type = std::uint8_t;
  using U = typename Traits::UpperNode;

  static constexpr pos_type NodeCap = Traits::kNodeCapacity;
  using Pools = NodePools<Traits>;
  using id_type = typename Pools::id_type;
  // using NodeType = Bplustree::NodeType;

  pos_type count = 0;
  std::size_t size = 0;
  pos_type level = 0;
  bool is_reversed = false;
  // children[count,NodeCap) は未規定。null_id 終端は管理しない。
  std::array<id_type, NodeCap> children{};

  explicit Node(pos_type lvl = 0) : Traits::NodeBase(), level(lvl) {}

  void refresh_metadata() {}
  void push_reverse_impl() {}
  void apply_lazy() {}

  U& get_parent() const {
    return Pools::template get<NodeType::Upper>(this->parent);
  }
};

/**
 * @brief Internal / BottomInternal の共通操作を派生型の静的型で選ぶ CRTP。
 * @details
 * Derived が持つ *_typed<IsBottom>() を呼び、Leaf 子と Internal 子で
 * 異なる処理を compile-time に確定する。フィールドを持たない mixin。
 * 既存の Internal& API から呼ぶ場合だけ、level による境界 dispatch を残す。
 *
 * これは実験版: 上層と最下層の具体型は兄弟クラスとし、
 * Traits::Internal を共通基底にして metadata・既存 API を共有する。
 */
// using Derived = Traits::UpperNode;
// constexpr bool IsBottom = false;
template <class Traits, class Derived, bool IsBottom>
struct NodeCRTP : Traits::Node {
  using Pools = NodePools<Traits>;
  using id_type = typename Pools::id_type;
  static constexpr id_type null_id = Pools::null_id;
  static constexpr pos_type NodeCap = Traits::kNodeCapacity;
  using Node = typename Traits::Node;
  using Node::Node;

 private:
  Derived& self() {
    if constexpr (IsBottom)
      return static_cast<typename Traits::BottomNode&>(*this);
    else
      return static_cast<typename Traits::UpperNode&>(*this);
  }

  const Derived& self() const {
    if constexpr (IsBottom)
      return static_cast<const typename Traits::BottomNode&>(*this);
    else
      return static_cast<const typename Traits::UpperNode&>(*this);
  }

 public:
  void sync_parent() {
    if (this->parent == null_id) return;
    auto& parent = Pools::template get<NodeType::Upper>(this->parent);
    parent.sizes[this->position] = this->size;
    parent.counts[this->position] = this->count;
  };

  template <NodeType Type>
  auto& get_child(pos_type index) const {
    assert(index < this->count);
    static_assert(!IsBottom ^ (Type == NodeType::Leaf));

    assert((this->level == 0 && Type == NodeType::Leaf) ||
           (this->level == 1 && Type == NodeType::Bottom) ||
           (this->level > 1 && Type == NodeType::Upper));

    return Pools::template get<Type>(this->children[index]);
  }

  std::size_t child_size(pos_type index) const {
    if constexpr (IsBottom) {
      return 1;
    } else {
      return self().sizes[index];
    }
  }

  pos_type child_count(pos_type index) const {
    if constexpr (IsBottom) {
      return 1;
    } else {
      // if (this->level == 1) return get_child<NodeType::Bottom>(index).count;
      // return get_child<NodeType::Upper>(index).count;
      return self().counts[index];
    }
  }

  id_type id() const {
    return Pools::id(self());
  }

  template <bool FromOther = true, bool ConsiderOtherSync = true, class Child>
  void move_child_ref(pos_type index, id_type child_id, Child& child,
                      id_type self_id = Pools::null_id) {
    assert(index < NodeCap && child_id != null_id);
    this->children[index] = child_id;
    if (index >= this->count) this->count = index + 1;
    if constexpr (!IsBottom) {
      self().sizes[index] = child.size;
      self().counts[index] = child.count;
    }
    if constexpr (FromOther) {
      this->size += child.size;
      if constexpr (ConsiderOtherSync) {
        assert(child.parent != null_id);
        auto& other = child.get_parent();
        assert(&other != this && other.size >= child.size);
        other.size -= child.size;
        if (child.position < other.count) other.count = child.position;
      }
      child.parent = self_id == null_id ? id() : self_id;
    }
    child.position = index;
  }

  template <bool FromOther = true, bool ConsiderOtherSync = true>
  void move_child(pos_type index, id_type child_id,
                  id_type self_id = Pools::null_id) {
    if constexpr (IsBottom) {
      move_child_ref<FromOther, ConsiderOtherSync>(
          index, child_id, Pools::template get<NodeType::Leaf>(child_id), self_id);
    } else if (this->level == 1) {
      move_child_ref<FromOther, ConsiderOtherSync>(
          index, child_id, Pools::template get<NodeType::Bottom>(child_id), self_id);
    } else {
      move_child_ref<FromOther, ConsiderOtherSync>(
          index, child_id, Pools::template get<NodeType::Upper>(child_id), self_id);
    }
  }

  // 同一親内の移動では既存のサイズ・個数キャッシュを再利用する。
  void shift_child(pos_type to, pos_type from) {
    const auto child_id = this->children[from];
    this->children[to] = child_id;
    if (to >= this->count) this->count = to + 1;
    if constexpr (IsBottom) {
      Pools::template get<NodeType::Leaf>(child_id).position = to;
    } else {
      self().sizes[to] = self().sizes[from];
      self().counts[to] = self().counts[from];
      if (this->level == 1)
        Pools::template get<NodeType::Bottom>(child_id).position = to;
      else
        Pools::template get<NodeType::Upper>(child_id).position = to;
    }
  }

  /** @brief 移動元の末尾区間を一括移動する。子の実サイズを使用する。
   * ### 計算量
   * O(移動する子の個数)。
   */
  void move_children(Derived& source, pos_type from, pos_type to,
                     pos_type length, id_type self_id) {
    assert(&source != &self() && from + length == source.count);
    assert(to + length <= NodeCap);
    if (!length) return;
    std::size_t moved = 0;
    auto transfer = [&]<NodeType Type>() {
      for (std::size_t i = 0; i < length; ++i) {
        const auto child_id = source.children[from + i];
        auto& child = Pools::template get<Type>(child_id);
        this->children[to + i] = child_id;
        if constexpr (!IsBottom) {
          assert(source.sizes[from + i] == child.size);
          assert(source.counts[from + i] == child.count);
          self().sizes[to + i] = source.sizes[from + i];
          self().counts[to + i] = source.counts[from + i];
          moved += source.sizes[from + i];
        }
        child.parent = self_id;
        child.position = static_cast<pos_type>(to + i);
      }
    };
    if constexpr (IsBottom) {
      transfer.template operator()<NodeType::Leaf>();
      moved = length;
    } else if (this->level == 1) {
      transfer.template operator()<NodeType::Bottom>();
    } else {
      transfer.template operator()<NodeType::Upper>();
    }
    assert(source.size >= moved);
    source.size -= moved;
    source.count = from;
    this->size += moved;
    this->count = std::max(this->count, static_cast<pos_type>(to + length));
  }

  void refresh() {
    self().refresh_metadata();
  }

  [[gnu::noinline]] void apply_reverse() requires (!IsBottom) {
    if (!this->is_reversed) return;
    this->is_reversed = false;
    auto reverse_children = [&]<NodeType Type>() {
      auto update = [&](std::size_t i) {
        auto& child = Pools::template get<Type>(this->children[i]);
        child.position = static_cast<pos_type>(i);
        if constexpr (!IsBottom) child.push_reverse();
      };
      const std::size_t count = this->count;
      for (std::size_t i = 0; i < count / 2; ++i) {
        const std::size_t j = count - 1 - i;
        std::swap(this->children[i], this->children[j]);
        if constexpr (!IsBottom) {
          std::swap(self().sizes[i], self().sizes[j]);
          std::swap(self().counts[i], self().counts[j]);
        }
        update(i);
        update(j);
      }
      if (count % 2) update(count / 2);
    };
    if constexpr (IsBottom)
      reverse_children.template operator()<NodeType::Leaf>();
    else if (this->level == 1)
      reverse_children.template operator()<NodeType::Bottom>();
    else
      reverse_children.template operator()<NodeType::Upper>();
  }

  void apply_reverse() requires (!(!IsBottom)) {
    if (!this->is_reversed) return;
    this->is_reversed = false;
    auto reverse_children = [&]<NodeType Type>() {
      auto update = [&](std::size_t i) {
        auto& child = Pools::template get<Type>(this->children[i]);
        child.position = static_cast<pos_type>(i);
        if constexpr (!IsBottom) child.push_reverse();
      };
      const std::size_t count = this->count;
      for (std::size_t i = 0; i < count / 2; ++i) {
        const std::size_t j = count - 1 - i;
        std::swap(this->children[i], this->children[j]);
        if constexpr (!IsBottom) {
          std::swap(self().sizes[i], self().sizes[j]);
          std::swap(self().counts[i], self().counts[j]);
        }
        update(i);
        update(j);
      }
      if (count % 2) update(count / 2);
    };
    if constexpr (IsBottom)
      reverse_children.template operator()<NodeType::Leaf>();
    else if (this->level == 1)
      reverse_children.template operator()<NodeType::Bottom>();
    else
      reverse_children.template operator()<NodeType::Upper>();
  }

  void push_reverse() {
    this->is_reversed ^= true;
    self().push_reverse_impl();
  }

  void materialize() {
    apply_reverse();
    self().apply_lazy();
  }

  bool insert(id_type child, pos_type index) {
    assert(child != null_id && index <= this->count && this->count < NodeCap);
    // move_child により count が増えるので、ループ上限を退避する。
    const pos_type old_count = this->count;
    for (pos_type i = old_count; i > index; --i)
      shift_child(i, i - 1);
    move_child<true, false>(index, child);
    if (this->count == NodeCap) return true;
    refresh();
    return false;
  }

  template <bool Reserved = false>
  id_type split(pos_type left_count = NodeCap / 2) {
    assert(this->count <= NodeCap && left_count <= this->count);
    assert(left_count < NodeCap && this->count - left_count < NodeCap);
    // 移動元のcountが縮むので、先に移動数を保存する。
    const pos_type right_count = this->count - left_count;
    // Pool 再確保で this が無効化されるため、ID と level を先に保存する。
    const id_type left_id = id();
    const pos_type current_level = this->level;

    auto f = [right_count, left_count](auto& left, auto& right,
                                       const id_type& right_id) -> void {
      right.move_children(left, left_count, 0, right_count, right_id);
      if (left_count) left.refresh();
      if (right_count) right.refresh();
    };
    id_type right_id;
    if constexpr (IsBottom) {
      right_id = Pools::make_bottom();
      auto& left = [&]() -> Derived& {
        if constexpr (Reserved) return self();
        else return Pools::template get<NodeType::Bottom>(left_id);
      }();
      auto& right = Pools::template get<NodeType::Bottom>(right_id);
      f(left, right, right_id);
    } else {
      right_id = Pools::make_upper(current_level);
      auto& left = [&]() -> Derived& {
        if constexpr (Reserved) return self();
        else return Pools::template get<NodeType::Upper>(left_id);
      }();
      auto& right = Pools::template get<NodeType::Upper>(right_id);
      f(left, right, right_id);
    }
    return right_id;
  }

  template <bool Recursive = true>
  bool erase(pos_type index) {
    assert(this->count < NodeCap && index < this->count);
    this->size -= child_size(index);
    if constexpr (IsBottom)
      Pools::template recycle<false>(this->children[index]);
    else
      Pools::template recycle<Recursive>(this->children[index]);

    for (pos_type i = index + 1; i < this->count; ++i)
      shift_child(i - 1, i);
    --this->count;
    sync_parent();
    // count 0のnodeではrefreshを呼ばないことを要請する。
    if (this->count == 0) return true;
    refresh();
    return false;
  }

  template <bool WithLazy = false>
  id_type locate(std::size_t index, bool* value_clean = nullptr) {
    apply_reverse();
    if constexpr (WithLazy) {
      self().apply_lazy();
    } else if constexpr (requires { Traits::lazy; }) {
      if constexpr (Traits::lazy) {
        if (value_clean && *value_clean && static_cast<Node*>(this)->pending)
          *value_clean = false;
      }
    }
    if constexpr (IsBottom) {
      assert(index < this->count);
      return this->children[index];
    } else {
      for (pos_type i = 0; i < this->count; ++i) {
        auto sz = child_size(i);
        if (index < sz) {
          if (this->level == 1)
            return get_child<NodeType::Bottom>(i).template locate<WithLazy>(
                index, value_clean);
          return get_child<NodeType::Upper>(i).template locate<WithLazy>(
              index, value_clean);
        }
        index -= sz;
      }
    }
    assert(false);
    return null_id;
  }
  void integrate() {
    if (this->parent == null_id) return;
    self().get_parent().integrate_child(this->position);
  }
};

template <class Traits>
struct BottomNode : Traits::BottomCRTP {
  using pos_type = std::uint8_t;
  static constexpr pos_type NodeCap = Traits::kNodeCapacity;
  static constexpr pos_type HalfNodeCap = NodeCap / 2;
  using NB = typename Traits::NodeBase;
  using L = typename Traits::Leaf;
  using N = typename Traits::Node;
  using U = typename Traits::UpperNode;
  using B = typename Traits::BottomNode;
  using CRTP = Traits::BottomCRTP;
  using Pools = NodePools<Traits>;
  using id_type = typename Pools::id_type;

  static constexpr id_type null_id = Pools::null_id;

  explicit BottomNode() : CRTP(0) {};
  using CRTP::apply_reverse;
  using CRTP::child_count;
  using CRTP::child_size;
  using CRTP::erase;
  using CRTP::get_child;
  using CRTP::id;
  using CRTP::insert;
  using CRTP::integrate;
  using CRTP::locate;
  using CRTP::materialize;
  using CRTP::move_child;
  using CRTP::push_reverse;
  using CRTP::refresh;
  using CRTP::split;
  using CRTP::sync_parent;
};

template <class Traits>
struct UpperNode : Traits::UpperCRTP {
  using pos_type = std::uint8_t;
  static constexpr pos_type NodeCap = Traits::kNodeCapacity;
  static constexpr pos_type HalfNodeCap = NodeCap / 2;
  using NB = typename Traits::NodeBase;
  using L = typename Traits::Leaf;
  using N = typename Traits::Node;
  using U = typename Traits::UpperNode;
  using B = typename Traits::BottomNode;
  using CRTP = Traits::UpperCRTP;
  using Pools = NodePools<Traits>;
  using id_type = typename Pools::id_type;

  static constexpr id_type null_id = Pools::null_id;

  std::array<id_type, NodeCap> sizes{};
  std::array<pos_type, NodeCap> counts{};

  explicit UpperNode(pos_type lvl) : CRTP(lvl) {};

  using CRTP::apply_reverse;
  using CRTP::child_count;
  using CRTP::child_size;
  using CRTP::erase;
  using CRTP::get_child;
  using CRTP::id;
  using CRTP::insert;
  using CRTP::integrate;
  using CRTP::locate;
  using CRTP::materialize;
  using CRTP::move_child;
  using CRTP::push_reverse;
  using CRTP::refresh;
  using CRTP::split;
  using CRTP::sync_parent;

  void integrate_child(pos_type index) {
    assert(this->level > 0 && index < this->count);
    if (child_count(index) == 0) {
      erase(index);
      return;
    }

    auto f = [this](auto& left, auto& right, const pos_type left_count,
                    const pos_type right_count, const bool to_left) -> void {
      left.materialize();
      right.materialize();
      // 右側のcountが移動ごとに縮むので、開始時の個数を保存する。
      if (to_left) {
        const id_type left_id = left.id();
        left.move_children(right, 0, left_count, right_count, left_id);
        left.refresh();
      } else {
        const id_type right_id = right.id();
        for (pos_type i = right_count; i > 0;) {
          --i;
          right.shift_child(left_count + i, i);
        }
        right.move_children(left, 0, 0, left_count, right_id);
        right.refresh();
      }
      this->sizes[left.position] = left.size;
      this->counts[left.position] = left.count;
      this->sizes[right.position] = right.size;
      this->counts[right.position] = right.count;
    };

    const std::size_t left_count = index ? child_count(index - 1) : 1000;
    const std::size_t middle_count = child_count(index);
    const std::size_t right_count =
        index + 1 < this->count ? child_count(index + 1) : 1000;
    if (left_count + middle_count < static_cast<std::size_t>(NodeCap)) {
      if (this->level == 1) {
        auto& left = this->template get_child<NodeType::Bottom>(index - 1);
        auto& right = this->template get_child<NodeType::Bottom>(index);
        f(left, right, left_count, middle_count, true);
      } else {
        auto& left = this->template get_child<NodeType::Upper>(index - 1);
        auto& right = this->template get_child<NodeType::Upper>(index);
        f(left, right, left_count, middle_count, true);
      }
    } else if (middle_count + right_count < static_cast<std::size_t>(NodeCap)) {
      if (this->level == 1) {
        auto& left = this->template get_child<NodeType::Bottom>(index);
        auto& right = this->template get_child<NodeType::Bottom>(index + 1);
        f(left, right, middle_count, right_count, false);
      } else {
        auto& left = this->template get_child<NodeType::Upper>(index);
        auto& right = this->template get_child<NodeType::Upper>(index + 1);
        f(left, right, middle_count, right_count, false);
      }
    } else {
      return;
    }
    erase(index);
  }
};

}  // namespace Bplustree
