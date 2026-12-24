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
 * @tparam Capacity 内部ノードの子 ID 配列容量（4～255）。
 */
template <class value_type, std::size_t Capacity = 32>
struct Traits {
  static_assert(4 <= Capacity && Capacity <= 255,
                "B+tree node capacity must be between 4 and 255");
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
 * @brief 全ノードに共通の親ノード ID と親内の位置。
 * @details Leaf / BottomNode / UpperNode は別々の Pool に格納する。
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
 * @details level==0 では Leaf、level==1 では BottomNode、level>1 では UpperNode を子とする。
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
 * @brief BottomNode / UpperNode の共通構造操作。
 * @details IsBottom で Leaf 子と内部ノード子の処理をコンパイル時に選ぶ。
 * Traits::Node の共通フィールドを継承し、Derived に metadata の hook を委譲する。
 * UpperNode の子の種類は level によって決まる。CRTP 自体はフィールドを追加しない。
 *
 * ### 計算量
 * 子の型付き参照・キャッシュ参照は O(1)、局所の移動・反転・分割は O(NodeCap)。
 * locate は最悪 O(NodeCap * 木の高さ)。Pool 再確保と派生 hook の計算量は別途考慮する。
 */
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
    return static_cast<Derived&>(*this);
  }

  const Derived& self() const {
    return static_cast<const Derived&>(*this);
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

  /** @brief 移動元の末尾区間を一括移動する。Upper では移動元の sizes/counts キャッシュを使用する。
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

 private:
  template <NodeType Type>
  void reverse_children() {
    static_assert(IsBottom == (Type == NodeType::Leaf));
    this->is_reversed = false;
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
  }

 public:
  void apply_reverse() {
    if (!this->is_reversed) return;
    if constexpr (IsBottom)
      reverse_children<NodeType::Leaf>();
    else if (this->level == 1)
      reverse_children<NodeType::Bottom>();
    else
      reverse_children<NodeType::Upper>();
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
    // shift_child により count が増えるので、ループ上限を退避する。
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

 private:
  /** @brief 位置探索用。子型を静的に指定して反転・Lazy を伝搬する。 */
  template <bool WithLazy, NodeType ChildType>
  void prepare_locate(bool* value_clean) {
    if (this->is_reversed) reverse_children<ChildType>();
    if constexpr (WithLazy) {
      if constexpr (requires { self().template apply_lazy_to_children<ChildType>(); })
        self().template apply_lazy_to_children<ChildType>();
      else
        self().apply_lazy();
    } else if constexpr (requires { Traits::lazy; }) {
      if constexpr (Traits::lazy) {
        if (value_clean && *value_clean && static_cast<Node*>(this)->pending)
          *value_clean = false;
      }
    }
  }

  template <bool WithLazy, NodeType ChildType>
  id_type locate_child(std::size_t& index, bool* value_clean) {
    prepare_locate<WithLazy, ChildType>(value_clean);
    for (pos_type i = 0; i < this->count; ++i) {
      const auto sz = child_size(i);
      if (index < sz) return this->children[i];
      index -= sz;
    }
    assert(false);
    return null_id;
  }

 public:
  /**
   * @brief 位置を Leaf ID に変換する。
   * @details UpperNode の level を入口で一度読み、カウンタで下降する。
   * level > 1 の間は Upper 子、最後の level == 1 では Bottom 子を選ぶ。
   * 反転・標準 Lazy の伝搬先も子型から静的に決める。
   * ### 計算量
   * O(NodeCap * 木の高さ)。
   */
  template <bool WithLazy = false>
  id_type locate(std::size_t index, bool* value_clean = nullptr) {
    if constexpr (IsBottom) {
      prepare_locate<WithLazy, NodeType::Leaf>(value_clean);
      assert(index < this->count);
      return this->children[index];
    } else {
      auto* node = &self();
      for (auto level = this->level; level > 1; --level) {
        assert(node->level == level);
        const auto child = node->template locate_child<WithLazy, NodeType::Upper>(
            index, value_clean);
        if (child == null_id) return null_id;
        node = &Pools::template get<NodeType::Upper>(child);
      }
      assert(node->level == 1);
      const auto child = node->template locate_child<WithLazy, NodeType::Bottom>(
          index, value_clean);
      if (child == null_id) return null_id;
      return Pools::template get<NodeType::Bottom>(child).template locate<WithLazy>(
          index, value_clean);
    }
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
