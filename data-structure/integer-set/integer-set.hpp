#pragma once

#include <bit>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

/**
 * @brief 整数専用の順序付き Set / Multiset（Patricia Trie）。
 * @tparam Key 64bit 以下の整数型（bool を除く）。
 * @tparam Multi 重複を許す場合 true。
 * @details 比較順は数値の昇順。分岐のない経路を圧縮し、異なるキーごとに
 * Leaf 1個、分岐ごとに Internal 1個を持つ。各部分木の要素数（重複を含む）
 * と Leaf 間の双方向リンクを保持する。
 *
 * ### 計算量
 * W = Key のビット幅、D = 異なるキーの数。
 * 探索・順位取得・挿入・削除は O(W)（挿入の Pool 拡張は償却）。
 * 走査の ++ / -- は O(1)。使用ノード数は最大 2D-1、Pool の容量は
 * 過去の最大 D に依存する。削除済み ID は再利用する。
 *
 * @par ユースケース
 * 整数キーの動的集合で、順位・k 番目の値・近傍検索に加えて XOR が最小/最大になる格納キーを求める。
 * 一般の比較器付きキーや構造的な分割・結合が必要な場合は B+tree Set と使い分ける。
 *
 * 実装例（Verify）: `data-structure/integer-set/verify/lc_predecessor_problem.cpp`、`data-structure/integer-set/verify/lc_set_xor_min.cpp`。
 */
template <std::integral Key = long long, bool Multi = false>
  requires (!std::same_as<Key, bool> && std::same_as<Key, std::remove_cv_t<Key>> &&
            sizeof(Key) <= sizeof(std::uint64_t))
class IntegerOrderedSet {
 public:
  using key_type = Key;
  using value_type = Key;
  using key_compare = std::less<Key>;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;

 private:
  using U = std::uint64_t;
  using UnsignedKey = std::make_unsigned_t<Key>;
  using Id = std::uint32_t;
  static constexpr Id nil = 0;
  static constexpr Id before = std::numeric_limits<Id>::max();

  struct Node {
    Key key{};  // Internal では共通 prefix の代表値（既に削除された値でもよい）。
    size_type count = 0;
    Id link[2]{};  // Internal: 左右の子、Leaf: prev / next。
    Id parent = nil;
    std::uint8_t width = 0;  // 0: Leaf、1..64: 分岐ビットの位置 + 1。
  };

  std::vector<Node> pool{Node{}};
  Id root = nil, first = nil, last = nil, free_head = nil;

  static U encode(Key key) {
    U x = static_cast<UnsignedKey>(key);
    if constexpr (std::is_signed_v<Key>)
      x ^= U{1} << (std::numeric_limits<UnsignedKey>::digits - 1);
    return x;
  }

  static bool branch(U x, U width) { return (x >> (width - 1)) & 1; }

  Id allocate(Node node) {
    if (free_head != nil) {
      const Id id = free_head;
      free_head = pool[id].parent;
      pool[id] = node;
      return id;
    }
    assert(pool.size() < before);
    const auto id = static_cast<Id>(pool.size());
    pool.push_back(node);
    return id;
  }

  void release(Id id) {
    pool[id].parent = free_head;
    free_head = id;
  }

  void replace(Id parent, Id old_id, Id new_id) {
    if (parent == nil) root = new_id;
    else pool[parent].link[pool[parent].link[1] == old_id] = new_id;
    if (new_id != nil) pool[new_id].parent = parent;
  }

  void add_count(Id id, size_type delta) {
    for (; id != nil; id = pool[id].parent) pool[id].count += delta;
  }
  void sub_count(Id id, size_type delta) {
    for (; id != nil; id = pool[id].parent) pool[id].count -= delta;
  }

  Id extreme(Id id, bool right) const {
    while (pool[id].width) id = pool[id].link[right];
    return id;
  }

  // x が探索経路の共通 prefix と異なる最初の部分木、または一致する Leaf。
  Id locate(U x) const {
    Id id = root;
    while (id != nil && pool[id].width) {
      const auto& n = pool[id];
      if (std::bit_width(x ^ encode(n.key)) > n.width) break;
      id = n.link[branch(x, n.width)];
    }
    return id;
  }

  Id find_leaf(Key key) const {
    const Id id = locate(encode(key));
    return id != nil && !pool[id].width && pool[id].key == key ? id : nil;
  }

  Id bound_leaf(Key key, bool upper) const {
    const Id id = locate(encode(key));
    if (id == nil) return nil;
    const auto& n = pool[id];
    // locate が Internal で停止した場合、部分木全体が key の片側にある。
    if (key < n.key || (!upper && key == n.key)) return extreme(id, false);
    return pool[extreme(id, true)].link[1];
  }

  Id xor_leaf(Key key, bool maximize) const {
    assert(!empty());
    const U x = encode(key);
    Id id = root;
    while (pool[id].width)
      id = pool[id].link[branch(x, pool[id].width) ^ maximize];
    return id;
  }

  size_type erase_leaf(Id id, bool single) {
    const size_type removed = single ? 1 : pool[id].count;
    if (removed < pool[id].count) {
      sub_count(id, removed);
      return removed;
    }
    const auto [prev, next] = pool[id].link;
    if (prev != nil) pool[prev].link[1] = next;
    else first = next;
    if (next != nil) pool[next].link[0] = prev;
    else last = prev;
    const Id parent = pool[id].parent;
    if (parent == nil) root = nil;
    else {
      const Id grand = pool[parent].parent;
      const Id sibling = pool[parent].link[pool[parent].link[0] == id];
      replace(grand, parent, sibling);
      sub_count(grand, removed);
      release(parent);
    }
    release(id);
    return removed;
  }

 public:
  /**
   * @brief 読み取り専用の順位付き iterator。
   * @details ++ / -- / * は O(1)。順位・任意距離の移動は O(W)。
   * 他のキーの挿入・削除や Pool の再確保では iterator は失効しない。
   * Multi で重複数を変更したキーの iterator はすべて失効する。
   * 参照・ポインタは Pool 再確保で失効する。
   */
  class iterator {
    friend class IntegerOrderedSet;
    const IntegerOrderedSet* owner = nullptr;
    Id id = nil;
    size_type offset = 0;

    iterator(const IntegerOrderedSet* owner, Id id, size_type offset = 0)
        : owner(owner), id(id), offset(offset) {}

    std::ptrdiff_t rank() const {
      if (id == before) return -1;
      if (id == nil) return static_cast<difference_type>(owner->size());
      auto result = offset;
      for (Id child = id, p = owner->pool[child].parent; p != nil;
           child = p, p = owner->pool[child].parent) {
        const auto& n = owner->pool[p];
        if (n.link[1] == child) result += owner->pool[n.link[0]].count;
      }
      return static_cast<difference_type>(result);
    }

   public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Key;
    using difference_type = std::ptrdiff_t;
    using reference = const Key&;
    using pointer = const Key*;

    iterator() = default;

    reference operator*() const {
      assert(owner && id != nil && id != before);
      return owner->pool[id].key;
    }
    pointer operator->() const { return &**this; }

    iterator& operator++() {
      assert(owner && id != nil);
      if (id == before) id = owner->first;
      else if (++offset == owner->pool[id].count) {
        id = owner->pool[id].link[1];
        offset = 0;
      }
      return *this;
    }
    iterator operator++(signed) { auto copy = *this; ++*this; return copy; }
    iterator& operator--() {
      assert(owner && id != before);
      if (offset) --offset;
      else {
        id = id == nil ? owner->last : owner->pool[id].link[0];
        if (id == nil) id = before;
        else offset = owner->pool[id].count - 1;
      }
      return *this;
    }
    iterator operator--(signed) { auto copy = *this; --*this; return copy; }

    iterator& operator+=(difference_type n) {
      if (n == 0) return *this;
      if (n == 1) return ++*this;
      if (n == -1) return --*this;
      const auto k = rank() + n;
      assert(-1 <= k && k <= static_cast<difference_type>(owner->size()));
      *this = k == -1 ? owner->bbegin() : owner->nth(static_cast<size_type>(k));
      return *this;
    }
    iterator& operator-=(difference_type n) { return *this += -n; }
    iterator operator+(difference_type n) const { auto copy = *this; return copy += n; }
    iterator operator-(difference_type n) const { auto copy = *this; return copy -= n; }
    friend iterator operator+(difference_type n, iterator it) { return it += n; }
    difference_type operator-(const iterator& other) const {
      assert(owner == other.owner);
      return rank() - other.rank();
    }
    reference operator[](difference_type n) const { return *(*this + n); }
    bool operator==(const iterator&) const = default;
    auto operator<=>(const iterator& other) const {
      assert(owner == other.owner);
      return rank() <=> other.rank();
    }
  };

  using const_iterator = iterator;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = reverse_iterator;

  IntegerOrderedSet() = default;
  template <std::input_iterator It>
  IntegerOrderedSet(It begin, It end) { insert(begin, end); }
  IntegerOrderedSet(const IntegerOrderedSet&) = default;
  IntegerOrderedSet& operator=(const IntegerOrderedSet&) = default;
  IntegerOrderedSet(IntegerOrderedSet&& other) : IntegerOrderedSet() { swap(*this, other); }
  IntegerOrderedSet& operator=(IntegerOrderedSet&& other) noexcept {
    swap(*this, other);
    return *this;
  }

  /** @brief 内容を交換する。両方の iterator・参照は失効する。O(1)。 */
  friend void swap(IntegerOrderedSet& a, IntegerOrderedSet& b) noexcept {
    using std::swap;
    swap(a.pool, b.pool);
    swap(a.root, b.root);
    swap(a.first, b.first);
    swap(a.last, b.last);
    swap(a.free_head, b.free_head);
  }

  size_type size() const { return root == nil ? 0 : pool[root].count; }
  bool empty() const { return root == nil; }
  key_compare key_comp() const { return {}; }
  iterator bbegin() const { return {this, before}; }
  iterator begin() const { return {this, first}; }
  iterator end() const { return {this, nil}; }
  iterator cbegin() const { return begin(); }
  iterator cend() const { return end(); }
  reverse_iterator rbegin() const { return reverse_iterator(end()); }
  reverse_iterator rend() const { return reverse_iterator(begin()); }
  const_reverse_iterator crbegin() const { return rbegin(); }
  const_reverse_iterator crend() const { return rend(); }

  /** @brief index 番目を返す。index == size() は end()。O(W)。 */
  iterator nth(size_type index) const {
    assert(index <= size());
    if (index == size()) return end();
    Id id = root;
    while (pool[id].width) {
      const auto& n = pool[id];
      const auto left_count = pool[n.link[0]].count;
      if (index < left_count) id = n.link[0];
      else {
        index -= left_count;
        id = n.link[1];
      }
    }
    return {this, id, index};
  }
  const Key& operator[](size_type index) const { return *nth(index); }

  /** @brief key 未満の要素数。O(W)。 */
  size_type order_of_key(Key key) const {
    const U x = encode(key);
    size_type result = 0;
    for (Id id = root; id != nil;) {
      const auto& n = pool[id];
      if (!n.width || std::bit_width(x ^ encode(n.key)) > n.width) {
        if (n.key < key) result += n.count;
        break;
      }
      const bool right = branch(x, n.width);
      if (right) result += pool[n.link[0]].count;
      id = n.link[right];
    }
    return result;
  }
  iterator lower_bound(Key key) const { return {this, bound_leaf(key, false)}; }
  iterator upper_bound(Key key) const { return {this, bound_leaf(key, true)}; }
  iterator min_ge(Key key) const { return lower_bound(key); }
  iterator min_gt(Key key) const { return upper_bound(key); }
  iterator max_lt(Key key) const { return --lower_bound(key); }
  iterator max_le(Key key) const { return --upper_bound(key); }
  std::pair<iterator, iterator> equal_range(Key key) const {
    return {lower_bound(key), upper_bound(key)};
  }
  iterator find(Key key) const { return {this, find_leaf(key)}; }
  bool contains(Key key) const { return find_leaf(key) != nil; }
  size_type count(Key key) const {
    const Id id = find_leaf(key);
    return id == nil ? 0 : pool[id].count;
  }

  /** @brief key との XOR を符号なし整数として最小 / 最大にする格納キー。空でないこと。O(W)。 */
  Key min_xor_key(Key key) const { return pool[xor_leaf(key, false)].key; }
  Key max_xor_key(Key key) const { return pool[xor_leaf(key, true)].key; }

  /** @brief 挿入位置と成功フラグ（Multi は常に true）を返す。O(W) 償却。 */
  std::pair<iterator, bool> insert(Key key) {
    if (empty()) {
      root = first = last = allocate(Node{key, 1});
      return {{this, root}, true};
    }
    const U x = encode(key);
    const Id id = locate(x);
    const auto width = std::bit_width(x ^ encode(pool[id].key));
    if (width == 0) {
      if constexpr (Multi) {
        add_count(id, 1);
        return {{this, id}, true};
      } else return {{this, id}, false};
    }

    // 共通 prefix が異なる部分木と新しい Leaf の上に分岐を1個追加する。
    const bool right = branch(x, width);
    const Id prev = right ? extreme(id, true) : pool[extreme(id, false)].link[0];
    const Id next = prev == nil ? first : pool[prev].link[1];
    const Id parent = pool[id].parent;
    const Id leaf = allocate(Node{key, 1, {prev, next}});
    const Id inner = allocate(Node{key, pool[id].count + 1,
                                   {right ? id : leaf, right ? leaf : id},
                                   parent, static_cast<std::uint8_t>(width)});
    pool[id].parent = pool[leaf].parent = inner;
    replace(parent, id, inner);
    add_count(parent, 1);
    if (prev != nil) pool[prev].link[1] = leaf;
    else first = leaf;
    if (next != nil) pool[next].link[0] = leaf;
    else last = leaf;
    return {{this, leaf}, true};
  }
  template <std::input_iterator It>
  void insert(It begin, It end) {
    for (; begin != end; ++begin) insert(*begin);
  }

  /** @brief key をすべて削除する。single_erase は1個だけ削除。O(W)。 */
  size_type erase(Key key, bool single_erase = false) {
    const Id id = find_leaf(key);
    return id == nil ? 0 : erase_leaf(id, single_erase);
  }

  /** @brief pos の要素を1個削除し、削除後の直後の位置を返す。O(W)。 */
  iterator erase(iterator pos) {
    assert(pos.owner == this && pos.id != nil && pos.id != before);
    const Id id = pos.id;
    const Id next = pool[id].link[1];
    const auto offset = pos.offset;
    const bool same = offset + 1 < pool[id].count;
    erase_leaf(id, true);
    return same ? iterator{this, id, offset} : iterator{this, next};
  }

  /** @brief 全要素を削除。Pool の容量は維持する。 */
  void clear() {
    pool.resize(1);
    root = first = last = free_head = nil;
  }

  /** @brief 範囲から再構築する。O(NW) 償却。 */
  template <std::input_iterator It>
  void assign(It begin, It end) {
    IntegerOrderedSet copy(begin, end);
    swap(*this, copy);
  }

  /** @brief 使用中のキーだけで Pool を再構築する。O(NW) 償却。 */
  void rebuild() { assign(begin(), end()); }
};

template <class Key = long long>
using IntegerSet = IntegerOrderedSet<Key, false>;
template <class Key = long long>
using IntegerMultiSet = IntegerOrderedSet<Key, true>;
