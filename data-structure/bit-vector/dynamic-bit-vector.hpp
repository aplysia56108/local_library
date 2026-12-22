#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__AVX2__)
// 競プロテンプレートの #define int long long が intrinsic の宣言に干渉しないようにする。
#pragma push_macro("int")
#undef int
#include <immintrin.h>
#pragma pop_macro("int")
#endif

/**
 * @brief 挿入・削除・rank・select に対応する動的ビット列。
 * @details 4096bit の packed Leaf と16分岐 Internal の B+tree。
 * Internal は子の長さ・1の個数の累積和を保持する。Leaf は256bit単位の
 * 累積和を持つ。添字・順位は0-indexed、rank は半開区間 [0, i)。
 * Size は Internal の prefix の格納型 (long long / uint32_t)。
 * uint32_t 版は列長が UINT32_MAX 以下。公開する添字・個数は long long のまま。
 * 上限を超える構築・挿入は std::length_error を送出する。
 *
 * ### 計算量
 * 構築 O(N)、各操作 O(log(N+1))（固定サイズの Leaf / Internal、
 * Pool 拡張は償却）。使用中のノードのメモリ O(N+1) ビット。
 * Pool の確保容量は過去の最大ノード数にも依存する。
 */
template <class Size>
class BasicDynamicBitVector {
  static_assert(std::is_same_v<Size, long long> || std::is_same_v<Size, std::uint32_t>);
  using Word = std::uint64_t;
  using Id = std::uint32_t;
  static constexpr Id nil = 0;
  static constexpr Id leaf_flag = Id{1} << 31;
  static constexpr long long words_per_leaf = 64;
  static constexpr long long leaf_capacity = 64 * words_per_leaf;
  static constexpr long long leaf_min = leaf_capacity / 4;
  static constexpr long long group_words = 4;
  static constexpr long long groups = words_per_leaf / group_words;
  static constexpr long long fanout = 16;
  static constexpr long long node_min = fanout / 2;

  static constexpr Word mask(long long bits) {
    return bits == 64 ? ~Word{0} : (Word{1} << bits) - 1;
  }
  static constexpr long long words_for(long long bits) {
    return (bits + 63) / 64;
  }

  struct alignas(64) Leaf {
    std::array<Word, words_per_leaf> words{};
    std::array<std::uint16_t, groups + 1> pref{};
    std::uint16_t length = 0, ones = 0;

    bool bit(long long pos) const {
      return (words[pos / 64] >> (pos % 64)) & 1;
    }

    // 構築・分割・結合時に累積和を再計算する。
    void refresh() {
      const long long used = words_for(length);
      const long long active = (used + group_words - 1) / group_words;
      long long sum = 0;
      for (long long g = 0; g < active; ++g) {
        for (long long j = g * group_words; j < std::min(used, (g + 1) * group_words); ++j)
          sum += std::popcount(words[j]);
        pref[g + 1] = static_cast<std::uint16_t>(sum);
      }
      ones = static_cast<std::uint16_t>(sum);
    }

    long long rank1(long long pos) const {
      if (pos == length) return ones;
      if (ones == 0) return 0;
      if (ones == length) return pos;
      const long long w = pos / 64, g = w / group_words;
      long long result = pref[g];
      for (long long j = g * group_words; j < w; ++j)
        result += std::popcount(words[j]);
      return result + std::popcount(words[w] & mask(pos % 64));
    }

    // 同じgroupにある場合のみ、完全なwordのpopcountを共有する。
    std::pair<long long,long long> rank1_pair(long long l, long long r) const {
      assert(0 <= l && l < r && r < length);
      constexpr long long group_bits = 64 * group_words;
      if (l/group_bits != r/group_bits) return {rank1(l),rank1(r)};
      if (ones == 0) return {0,0};
      if (ones == length) return {l,r};
      const long long wl = l/64, wr = r/64;
      const long long g = l/group_bits;
      long long a = pref[g];
      for (long long j = g*group_words; j < wl; ++j)
        a += std::popcount(words[j]);
      long long b = a;
      for (long long j = wl; j < wr; ++j)
        b += std::popcount(words[j]);
      return {a + std::popcount(words[wl] & mask(l%64)),
              b + std::popcount(words[wr] & mask(r%64))};
    }

    void insert(long long pos, bool value) {
      assert(length < leaf_capacity);
      const long long start = pos / 64;
      const long long off = pos % 64;
      const long long used = words_for(length + 1);
      const long long active = (used + group_words - 1) / group_words;
      const Word low = mask(off);
      Word carry = words[start] >> 63;
      words[start] = (words[start] & low) |
                     ((words[start] & ~low) << 1) |
                     (Word{value} << off);
      long long j = start + 1;
      // carry は旧境界から押し出されたbit。prefix をシフトと同時に差分更新する。
      for (long long g = start / group_words + 1; g < active; ++g) {
#if defined(__AVX2__)
        if (j + 4 <= g * group_words) {
          // word間のcarryを隣のlaneへ渡し、一度に4 wordをシフトする。
          const auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(words.data()+j));
          const auto prev = _mm256_srli_epi64(_mm256_permute4x64_epi64(v,_MM_SHUFFLE(2,1,0,0)),63);
          const auto in = _mm256_blend_epi32(prev,_mm256_set_epi64x(0,0,0,static_cast<long long>(carry)),0x03);
          carry = words[j+3] >> 63;
          _mm256_storeu_si256(reinterpret_cast<__m256i*>(words.data()+j),
                              _mm256_or_si256(_mm256_slli_epi64(v,1),in));
          j += 4;
        }
#endif
        for (; j < g * group_words; ++j) {
          const Word next = words[j] >> 63;
          words[j] = (words[j] << 1) | carry;
          carry = next;
        }
        pref[g] += static_cast<long long>(value) - static_cast<long long>(carry);
      }
      for (; j < used; ++j) {
        const Word next = words[j] >> 63;
        words[j] = (words[j] << 1) | carry;
        carry = next;
      }
      ++length;
      ones += value;
      pref[active] = ones;
    }

    void erase(long long pos, bool value) {
      const long long start = pos / 64;
      const long long used = words_for(length);
      const long long active = (words_for(length - 1) + group_words - 1) / group_words;
      const Word low = mask(pos % 64);
      const Word carry = start + 1 < used ? words[start + 1] << 63 : 0;
      words[start] = (words[start] & low) | ((words[start] >> 1) & ~low) | carry;
      long long j = start + 1;
      // 次の group の先頭bitが境界を越えて入る。最後の group は ones で確定する。
      for (long long g = start / group_words + 1; g < active; ++g) {
#if defined(__AVX2__)
        if (j + 4 <= g * group_words) {
          const auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(words.data()+j));
          const auto next = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(words.data()+j+1));
          const auto in = _mm256_slli_epi64(next,63);
          _mm256_storeu_si256(reinterpret_cast<__m256i*>(words.data()+j),
                              _mm256_or_si256(_mm256_srli_epi64(v,1),in));
          j += 4;
        }
#endif
        for (; j < g * group_words; ++j)
          words[j] = (words[j] >> 1) | (words[j + 1] << 63);
        pref[g] += static_cast<long long>(words[j] & 1) - static_cast<long long>(value);
      }
      for (; j + 1 < used; ++j)
        words[j] = (words[j] >> 1) | (words[j + 1] << 63);
      if (j < used) words[j] >>= 1;
      --length;
      ones -= value;
      pref[active] = ones;
    }

    void set(long long pos, bool value) {
      const bool old = bit(pos);
      if (old == value) return;
      words[pos / 64] ^= Word{1} << (pos % 64);
      const long long delta = value ? 1 : -1;
      ones += delta;
      const long long active = (words_for(length) + group_words - 1) / group_words;
      for (long long g = pos / (64 * group_words) + 1; g <= active; ++g)
        pref[g] += delta;
    }

    // 同一 Leaf 内で [min(from,to), max(from,to)] だけをシフトする。
    // to は削除後の挿入位置。length は変化しない。
    void move(long long from, long long to, bool old, bool value) {
      assert(from != to);
      if (old == value && (ones == 0 || ones == length)) return;
      const bool forward = from < to;
      const long long lo = std::min(from,to), hi = std::max(from,to);
      constexpr long long group_bits = 64 * group_words;
      const long long active = (words_for(length) + group_words - 1) / group_words;
      // 移動範囲内の境界だけ、移動で境界を通過する旧bitを使って差分更新。
      for (long long g = lo / group_bits + 1; g <= hi / group_bits; ++g) {
        const long long boundary = g * group_bits;
        pref[g] += forward ? static_cast<long long>(bit(boundary)) - old
                           : static_cast<long long>(value) - bit(boundary - 1);
      }
      const long long delta = static_cast<long long>(value) - old;
      if (delta) {
        for (long long g = hi / group_bits + 1; g <= active; ++g) pref[g] += delta;
        ones += delta;
      }

      const long long first = lo / 64, last = hi / 64;
      const Word low = mask(lo % 64), high = mask(hi % 64 + 1);
      if (first == last) {
        // 1 word 内では移動範囲外をマスクで保存する。
        const Word range = high & ~low;
        const Word shifted = forward ? words[first] >> 1 : words[first] << 1;
        const Word dest = Word{1} << (to % 64);
        words[first] = (words[first] & ~range) | (shifted & range & ~dest) |
                       (Word{value} << (to % 64));
      } else if (forward) {
        words[first] = (words[first] & low) |
                       (((words[first] >> 1) | (words[first + 1] << 63)) & ~low);
        for (long long j = first + 1; j < last; ++j)
          words[j] = (words[j] >> 1) | (words[j + 1] << 63);
        words[last] = (words[last] & ~high) |
                      ((words[last] >> 1) & mask(to % 64)) |
                      (Word{value} << (to % 64));
      } else {
        words[last] = (words[last] & ~high) |
                      (((words[last] << 1) | (words[last - 1] >> 63)) & high);
        for (long long j = last - 1; j > first; --j)
          words[j] = (words[j] << 1) | (words[j - 1] >> 63);
        words[first] = (words[first] & low) |
                       ((words[first] << 1) & ~mask(to % 64 + 1)) |
                       (Word{value} << (to % 64));
      }
    }

    long long select(long long k, bool value) const {
      const long long active = (words_for(length) + group_words - 1) / group_words;
      long long g = 0;
      auto count_before_group = [&](long long i) -> long long {
        return value ? pref[i] : std::min<long long>(length, i * group_words * 64) - pref[i];
      };
      while (g + 1 < active && count_before_group(g + 1) <= k) ++g;
      k -= count_before_group(g);
      const long long used = words_for(length);
      for (long long j = g * group_words; j < std::min(used, (g + 1) * group_words); ++j) {
        Word w = value ? words[j] : ~words[j];
        w &= mask(std::min<long long>(64, length - j * 64));
        const long long count = std::popcount(w);
        if (k < count) {
          while (k-- > 0) w &= w - 1;
          return j * 64 + std::countr_zero(w);
        }
        k -= count;
      }
      assert(false);
      return length;
    }
  };

  struct Node {
    // split 前に1個だけ超過を許す。prefix は child[0..i) の合計。
    std::array<Id, fanout + 1> child{};
    std::array<Size, fanout + 2> sizes{}, ones{};
    std::uint8_t count = 0;
  };

  template <class T>
  struct Pool {
    std::vector<T> data;
    std::vector<Id> free_ids;

    Id allocate(const T& value) {
      if (!free_ids.empty()) {
        const Id id = free_ids.back();
        free_ids.pop_back();
        data[id - 1] = value;
        return id;
      }
      assert(data.size() < leaf_flag - 1);
      data.push_back(value);
      return static_cast<Id>(data.size());
    }
    void release(Id id) { free_ids.push_back(id); }
    T& operator[](Id id) { return data[id - 1]; }
    const T& operator[](Id id) const { return data[id - 1]; }
    void clear() { data.clear(); free_ids.clear(); }
  };

  Pool<Leaf> leaves;
  Pool<Node> nodes;
  Id root = nil;

  static bool is_leaf(Id id) { return id & leaf_flag; }
  Leaf& leaf(Id id) { return leaves[id ^ leaf_flag]; }
  const Leaf& leaf(Id id) const { return leaves[id ^ leaf_flag]; }
  Id make_leaf(const Leaf& l) { return leaf_flag | leaves.allocate(l); }
  void release(Id id) {
    if (is_leaf(id)) leaves.release(id ^ leaf_flag);
    else nodes.release(id);
  }

  long long size_of(Id id) const {
    if (id == nil) return 0;
    if (is_leaf(id)) return leaf(id).length;
    return nodes[id].sizes[nodes[id].count];
  }
  long long ones_of(Id id) const {
    if (id == nil) return 0;
    if (is_leaf(id)) return leaf(id).ones;
    return nodes[id].ones[nodes[id].count];
  }

  void refresh(Node& n) {
    n.sizes[0] = n.ones[0] = 0;
    for (long long j = 0; j < n.count; ++j) {
      n.sizes[j + 1] = n.sizes[j] + size_of(n.child[j]);
      n.ones[j + 1] = n.ones[j] + ones_of(n.child[j]);
    }
  }

  // 境界は右側の子へ、末尾の位置だけは最右の子へ進む。
  // 最大16分岐の短いprefix配列を線形探索する。
  static long long child_at(const Node& n, long long pos) {
    const long long last = n.count - 1;
    // 最右の子を先に判定すれば、残りの探索では末尾チェックが不要。
    if (n.sizes[last] <= pos) return last;
    long long l = 0;
    while (n.sizes[l+1] <= pos) ++l;
    return l;
  }

  static void add_suffix(Node& n, long long at, long long ds, long long d1) {
#if defined(__AVX2__)
    if constexpr (std::is_same_v<Size, std::uint32_t>) {
      // 2つの8 laneに分けてprefixを更新する。countより先の未使用prefixは
      // 値を参照せず、子が増える場合はrefreshで再計算される。
      const auto atv = _mm256_set1_epi32(static_cast<std::int32_t>(at));
      const auto dsv = _mm256_set1_epi32(static_cast<std::int32_t>(ds));
      const auto d1v = _mm256_set1_epi32(static_cast<std::int32_t>(d1));
      const auto i0 = _mm256_setr_epi32(1,2,3,4,5,6,7,8);
      const auto i1 = _mm256_setr_epi32(9,10,11,12,13,14,15,16);
      const auto m0 = _mm256_cmpgt_epi32(i0,atv);
      const auto m1 = _mm256_cmpgt_epi32(i1,atv);
      auto add = [&](auto* p, auto delta) {
        auto* a = reinterpret_cast<__m256i*>(p+1);
        auto* b = reinterpret_cast<__m256i*>(p+9);
        _mm256_storeu_si256(a,_mm256_add_epi32(_mm256_loadu_si256(a),_mm256_and_si256(m0,delta)));
        _mm256_storeu_si256(b,_mm256_add_epi32(_mm256_loadu_si256(b),_mm256_and_si256(m1,delta)));
      };
      add(n.sizes.data(),dsv);
      add(n.ones.data(),d1v);
      return;
    }
#endif
    for (long long j = at + 1; j <= n.count; ++j) {
      n.sizes[j] += ds;
      n.ones[j] += d1;
    }
  }

  // 共通の Internal では削除・挿入を相殺して、区間と suffix を一度だけ更新。
  static void adjust_move(Node& n, long long from, long long to, bool old, bool value) {
    const bool forward = from < to;
    const long long lo = std::min(from,to), hi = std::max(from,to);
    const long long ds = forward ? -1 : 1;
    const long long d1 = forward ? -static_cast<long long>(old) : value;
    for (long long j = lo + 1; j <= hi; ++j) {
      n.sizes[j] += ds;
      n.ones[j] += d1;
    }
    const long long delta = static_cast<long long>(value) - old;
    if (delta) add_suffix(n,hi,0,delta);
  }

  long long rank_in(Id id, long long pos) const {
    long long result = 0;
    while (!is_leaf(id)) {
      const auto& n = nodes[id];
      if (pos == 0) return result;
      if (pos == n.sizes[n.count]) return result + n.ones[n.count];
      const long long j = child_at(n, pos);
      result += n.ones[j];
      pos -= n.sizes[j];
      id = n.child[j];
    }
    return result + leaf(id).rank1(pos);
  }

  struct InsertResult {
    long long rank;
    Id right = nil;
  };

  InsertResult insert_in(Id id, long long pos, bool value) {
    if (is_leaf(id)) {
      const long long rank = leaf(id).rank1(pos);
      if (leaf(id).length < leaf_capacity) {
        leaf(id).insert(pos, value);
        return {rank};
      }
      // 満杯の Leaf を word 境界で二分する。allocate で参照は失効し得る。
      Leaf right;
      auto& left = leaf(id);
      constexpr long long half = words_per_leaf / 2;
      std::copy(left.words.begin() + half, left.words.end(), right.words.begin());
      std::fill(left.words.begin() + half, left.words.end(), Word{0});
      left.length = right.length = half * 64;
      left.refresh();
      right.refresh();
      if (pos < left.length) left.insert(pos, value);
      else right.insert(pos - left.length, value);
      return {rank, make_leaf(right)};
    }

    const long long j = child_at(nodes[id], pos);
    const long long before = nodes[id].ones[j];
    const Id child = nodes[id].child[j];
    const auto result = insert_in(child, pos - nodes[id].sizes[j], value);
    auto& n = nodes[id];  // 再確保後に取り直す。
    if (result.right == nil) {
      add_suffix(n, j, 1, value);
      return {before + result.rank};
    }
    for (long long k = n.count; k > j + 1; --k) n.child[k] = n.child[k - 1];
    n.child[j + 1] = result.right;
    ++n.count;
    if (n.count <= fanout) {
      refresh(n);
      return {before + result.rank};
    }
    Node right;
    const long long half = n.count / 2;
    right.count = n.count - half;
    std::copy_n(n.child.begin() + half, right.count, right.child.begin());
    n.count = static_cast<std::uint8_t>(half);
    refresh(n);
    refresh(right);
    return {before + result.rank, nodes.allocate(right)};
  }

  bool underfull(Id id) const {
    return is_leaf(id) ? leaf(id).length < leaf_min : nodes[id].count < node_min;
  }

  // 左右の兄弟を結合できるなら結合して true、そうでなければ再分配。
  // Leaf は word 単位で連結してから、word 境界で分割する。
  bool rebalance(Id left, Id right) {
    if (is_leaf(left)) {
      auto& a = leaf(left);
      auto& b = leaf(right);
      const long long total = a.length + b.length;
      std::array<Word, 2 * words_per_leaf> packed{};
      std::copy_n(a.words.begin(), words_for(a.length), packed.begin());
      const long long start = a.length / 64, shift = a.length % 64;
      for (long long j = 0; j < words_for(b.length); ++j) {
        packed[start + j] |= b.words[j] << shift;
        if (shift) packed[start + j + 1] |= b.words[j] >> (64 - shift);
      }
      const bool merged = total <= leaf_capacity;
      const long long first = merged ? total : (total / 128) * 64;
      auto fill = [&](Leaf& l, long long word_begin, long long length) {
        l.words.fill(0);
        std::copy_n(packed.begin() + word_begin, words_for(length), l.words.begin());
        if (length % 64) l.words[length / 64] &= mask(length % 64);
        l.length = static_cast<std::uint16_t>(length);
        l.refresh();
      };
      fill(a, 0, first);
      if (merged) release(right);
      else fill(b, first / 64, total - first);
      return merged;
    }

    auto& a = nodes[left];
    auto& b = nodes[right];
    const long long total = a.count + b.count;
    std::array<Id, 2 * fanout> children{};
    std::copy_n(a.child.begin(), a.count, children.begin());
    std::copy_n(b.child.begin(), b.count, children.begin() + a.count);
    const bool merged = total <= fanout;
    a.count = static_cast<std::uint8_t>(merged ? total : total / 2);
    std::copy_n(children.begin(), a.count, a.child.begin());
    refresh(a);
    if (merged) release(right);
    else {
      b.count = static_cast<std::uint8_t>(total - a.count);
      std::copy_n(children.begin() + a.count, b.count, b.child.begin());
      refresh(b);
    }
    return merged;
  }

  std::pair<bool, long long> erase_in(Id id, long long pos) {
    if (is_leaf(id)) {
      auto& l = leaf(id);
      const std::pair<bool, long long> result{l.bit(pos), l.rank1(pos)};
      l.erase(pos, result.first);
      return result;
    }

    auto& n = nodes[id];  // erase 中は Pool の data は拡張しない。
    const long long j = child_at(n, pos);
    const Id child = n.child[j];
    const long long before = n.ones[j];
    auto result = erase_in(child, pos - n.sizes[j]);
    if (underfull(child) && n.count > 1) {
      const long long k = j == 0 ? 0 : j - 1;
      if (rebalance(n.child[k], n.child[k + 1])) {
        for (long long p = k + 1; p + 1 < n.count; ++p) n.child[p] = n.child[p + 1];
        --n.count;
      }
      refresh(n);
    } else add_suffix(n, j, -1, -static_cast<long long>(result.first));
    result.second += before;
    return result;
  }

  std::pair<bool, long long> set_in(Id id, long long pos, bool value) {
    if (is_leaf(id)) {
      auto& l = leaf(id);
      const std::pair<bool, long long> result{l.bit(pos), l.rank1(pos)};
      l.set(pos, value);
      return result;
    }
    auto& n = nodes[id];
    const long long j = child_at(n, pos);
    auto result = set_in(n.child[j], pos - n.sizes[j], value);
    result.second += n.ones[j];
    const long long delta = static_cast<long long>(value) - result.first;
    if (delta) add_suffix(n, j, 0, delta);
    return result;
  }

  static void check_length(long long n) {
    if constexpr (std::is_same_v<Size, std::uint32_t>) {
      if (n > std::numeric_limits<Size>::max())
        throw std::length_error("DynamicBitVector32 length exceeds UINT32_MAX");
    }
  }

  // 入力形式に関係なく、Leaf の分布と Internal の構築処理を共有する。
  template <class Fill>
  void build(long long n, Fill fill) {
    check_length(n);
    clear();
    if (!n) return;
    // 75% を目安に均等分割し、末尾だけ極端に小さくならないようにする。
    constexpr long long target = leaf_capacity * 3 / 4;
    const long long blocks = 1 + (n - 1) / target;
    leaves.data.reserve(blocks);
    std::vector<Id> level;
    level.reserve(blocks);
    long long pos = 0;
    for (long long i = 0; i < blocks; ++i) {
      Leaf l;
      l.length = static_cast<std::uint16_t>(n / blocks + (i < n % blocks));
      fill(l, pos);
      pos += l.length;
      l.refresh();
      level.push_back(make_leaf(l));
    }
    while (level.size() > 1) {
      const long long m = static_cast<long long>(level.size());
      const long long count = 1 + (m - 1) / fanout;
      std::vector<Id> next;
      next.reserve(count);
      long long p = 0;
      for (long long j = 0; j < count; ++j) {
        Node node;
        node.count = static_cast<std::uint8_t>(m / count + (j < m % count));
        std::copy_n(level.begin() + p, node.count, node.child.begin());
        p += node.count;
        refresh(node);
        next.push_back(nodes.allocate(node));
      }
      level.swap(next);
    }
    root = level.front();
  }

 public:
  BasicDynamicBitVector() = default;
  template <class Bit>
  explicit BasicDynamicBitVector(const std::vector<Bit>& a) { assign(a); }

  BasicDynamicBitVector(const BasicDynamicBitVector&) = default;
  BasicDynamicBitVector& operator=(const BasicDynamicBitVector&) = default;
  BasicDynamicBitVector(BasicDynamicBitVector&& other) noexcept { swap(*this, other); }
  BasicDynamicBitVector& operator=(BasicDynamicBitVector&& other) noexcept {
    swap(*this, other);
    return *this;
  }
  friend void swap(BasicDynamicBitVector& a, BasicDynamicBitVector& b) noexcept {
    using std::swap;
    swap(a.leaves, b.leaves);
    swap(a.nodes, b.nodes);
    swap(a.root, b.root);
  }

  /**
   * @brief ビット列を O(N) で構築する。a の値は 0 または 1。
   * @details AVX2 が有効な場合、1/4/8 byte の整数入力を64bit単位でパックする。
   * vector<bool> や他の型は従来のscalar構築を使用する。
   */
  template <class Bit>
  void assign(const std::vector<Bit>& a) {
    build(static_cast<long long>(a.size()), [&](Leaf& l, long long pos) {
      long long j = 0;
#if defined(__AVX2__)
      // vector<bool> のproxyやその他の型は従来のscalar実装を使う。
      if constexpr (std::is_integral_v<Bit> && !std::is_same_v<Bit, bool> &&
                    (sizeof(Bit) == 1 || sizeof(Bit) == 4 || sizeof(Bit) == 8)) {
        const auto zero = _mm256_setzero_si256();
        for (; j + 64 <= l.length; j += 64) {
#ifndef NDEBUG
          for (long long k = 0; k < 64; ++k)
            assert(a[pos+j+k] == 0 || a[pos+j+k] == 1);
#endif
          const Bit* p = a.data() + pos + j;
          Word word = 0;
          if constexpr (sizeof(Bit) == 1) {
            const auto low = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
            const auto high = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p+32));
            word = static_cast<std::uint32_t>(~_mm256_movemask_epi8(_mm256_cmpeq_epi8(low,zero)));
            word |= Word(static_cast<std::uint32_t>(~_mm256_movemask_epi8(_mm256_cmpeq_epi8(high,zero)))) << 32;
          } else if constexpr (sizeof(Bit) == 4) {
            for (long long k = 0; k < 64; k += 8) {
              const auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p+k));
              const auto bits = static_cast<std::uint32_t>(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpeq_epi32(v,zero))));
              word |= Word(0xff ^ bits) << k;
            }
          } else {
            for (long long k = 0; k < 64; k += 4) {
              const auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p+k));
              const auto bits = static_cast<std::uint32_t>(_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpeq_epi64(v,zero))));
              word |= Word(0xf ^ bits) << k;
            }
          }
          l.words[j/64] = word;
        }
      }
#endif
      for (; j < l.length; ++j) {
        assert(a[pos + j] == 0 || a[pos + j] == 1);
        l.words[j / 64] |= Word{static_cast<bool>(a[pos + j])} << (j % 64);
      }
    });
  }

  /**
   * @brief 64bit 単位でパック済みの n ビットを直接構築する。
   * @details i 番目のビットは packed[i/64] の下位から i%64 番目。
   * n >= 0、packed.size() == ceil(n/64) が必要。末尾の未使用ビットは無視する。
   *
   * ### 計算量
   * O(1+ceil(N/64)) 時間（固定サイズの Leaf / Internal）。
   */
  void assign_packed(const std::vector<std::uint64_t>& packed, long long n) {
    check_length(n);
    assert(n >= 0 && packed.size() == static_cast<std::size_t>(n / 64 + (n % 64 != 0)));
    build(n, [&](Leaf& l, long long pos) {
      const long long used = words_for(l.length);
      const long long start = pos / 64, shift = pos % 64;
      if (shift == 0) {
        std::copy_n(packed.begin() + start, used, l.words.begin());
      } else {
        // Leaf は均等分割のため word 境界に揃わない。隣接する word を合わせる。
        for (long long j = 0; j + 1 < used; ++j)
          l.words[j] = (packed[start + j] >> shift) |
                       (packed[start + j + 1] << (64 - shift));
        l.words[used - 1] = packed[start + used - 1] >> shift;
        if (start + used < static_cast<long long>(packed.size()))
          l.words[used - 1] |= packed[start + used] << (64 - shift);
      }
      // 次の Leaf や入力末尾のパディングを混ぜない。
      if (l.length % 64) l.words[used - 1] &= mask(l.length % 64);
    });
  }

  long long size() const { return size_of(root); }
  bool empty() const { return root == nil; }
  long long count1() const { return ones_of(root); }
  long long count0() const { return size() - count1(); }

  /** @brief 全要素を削除する。Pool 容量は保持される。 */
  void clear() {
    leaves.clear();
    nodes.clear();
    root = nil;
  }

  /** @brief pos 番目のビットを取得する。 */
  bool operator[](long long pos) const {
    assert(0 <= pos && pos < size());
    Id id = root;
    while (!is_leaf(id)) {
      const auto& n = nodes[id];
      const long long j = child_at(n, pos);
      pos -= n.sizes[j];
      id = n.child[j];
    }
    return leaf(id).bit(pos);
  }

  /** @brief [0, pos) の1の個数。 */
  long long rank1(long long pos) const {
    assert(0 <= pos && pos <= size());
    if (pos == 0) return 0;
    if (pos == size()) return count1();
    return rank_in(root, pos);
  }
  long long rank0(long long pos) const { return pos - rank1(pos); }
  long long rank(long long pos, bool value) const {
    const auto r = rank1(pos);
    return value ? r : pos - r;
  }

  /** @brief 2つの prefix rank を求める。共通経路を一度だけ下降する。 */
  std::pair<long long, long long> rank1_pair(long long l, long long r) const {
    assert(0 <= l && l <= r && r <= size());
    if (l == r) {
      const auto v = rank1(l);
      return {v, v};
    }
    if (l == 0) return {0, rank1(r)};
    if (r == size()) return {rank1(l), count1()};
    Id id = root;
    long long before = 0;
    while (!is_leaf(id)) {
      const auto& n = nodes[id];
      const long long i = child_at(n, l);
      // l < r < size_of(id) なので、右端は左端の子以降に存在する。
      long long j = i;
      while (n.sizes[j+1] <= r) ++j;
      if (i != j)
        return {before + n.ones[i] + rank_in(n.child[i], l - n.sizes[i]),
                before + n.ones[j] + rank_in(n.child[j], r - n.sizes[j])};
      before += n.ones[i];
      l -= n.sizes[i];
      r -= n.sizes[i];
      id = n.child[i];
    }
    const auto [a,b] = leaf(id).rank1_pair(l,r);
    return {before + a,before + b};
  }

  /** @brief {pos 番目のビット, [0,pos) の1の個数}。 */
  std::pair<bool, long long> access_rank(long long pos) const {
    assert(0 <= pos && pos < size());
    Id id = root;
    long long before = 0;
    while (!is_leaf(id)) {
      const auto& n = nodes[id];
      const long long j = child_at(n, pos);
      before += n.ones[j];
      pos -= n.sizes[j];
      id = n.child[j];
    }
    return {leaf(id).bit(pos), before + leaf(id).rank1(pos)};
  }

  /** @brief value の k 番目の位置。存在しなければ size()。 */
  long long select(long long k, bool value) const {
    assert(k >= 0);
    if (k >= (value ? count1() : count0())) return size();
    Id id = root;
    long long offset = 0;
    while (!is_leaf(id)) {
      const auto& n = nodes[id];
      auto count_before = [&](long long j) {
        return value ? n.ones[j] : n.sizes[j] - n.ones[j];
      };
      // k はこのノード内の value の個数未満なので、終端のprefixで必ず停止する。
      // 同値のprefix (value を含まない子) も飛ばして最右の候補を選ぶ。
      long long l = 0;
      while (count_before(l+1) <= k) ++l;
      k -= count_before(l);
      offset += n.sizes[l];
      id = n.child[l];
    }
    return offset + leaf(id).select(k, value);
  }
  long long select1(long long k) const { return select(k, true); }
  long long select0(long long k) const { return select(k, false); }

  /** @brief pos に value を挿入し、挿入前の [0,pos) の1の個数を返す。 */
  long long insert_rank(long long pos, bool value) {
    assert(0 <= pos && pos <= size());
    if constexpr (std::is_same_v<Size, std::uint32_t>) check_length(size() + 1);
    if (root == nil) {
      Leaf l;
      l.insert(0, value);
      root = make_leaf(l);
      return 0;
    }
    const auto result = insert_in(root, pos, value);
    if (result.right != nil) {
      Node n;
      n.count = 2;
      n.child[0] = root;
      n.child[1] = result.right;
      refresh(n);
      root = nodes.allocate(n);
    }
    return result.rank;
  }

  /** @brief pos を削除し、{元のビット, 削除前の [0,pos) の1の個数} を返す。 */
  std::pair<bool, long long> erase_rank(long long pos) {
    assert(0 <= pos && pos < size());
    const auto result = erase_in(root, pos);
    while (!is_leaf(root) && nodes[root].count == 1) {
      const Id old = root;
      root = nodes[old].child[0];
      release(old);
    }
    if (size() == 0) {
      release(root);
      root = nil;
    }
    return result;
  }

  /** @brief pos を更新し、{元のビット, 更新前の [0,pos) の1の個数} を返す。 */
  std::pair<bool, long long> set_rank(long long pos, bool value) {
    assert(0 <= pos && pos < size());
    return set_in(root, pos, value);
  }

  struct MoveRanks {
    bool previous;
    long long old_rank, new_rank;
  };

  /**
   * @brief from のビットを削除し、削除後の列の to の直前に value を挿入する。
   * @details 0 <= from,to < size()。to は削除後の添字（末尾挿入可）。
   * 戻り値は {削除したビット, 削除前の rank1(from), 挿入直前の rank1(to)}。
   * 両端の経路を先に探索し、構造変更が不要なら共通 Internal の更新を融合する。
   * 同一 Leaf では移動範囲だけをシフトし、再平衡が必要な場合は通常の削除・挿入に戻る。
   *
   * ### 計算量
   * O(log(N+1)) 償却。列長は変化しない。
   */
  MoveRanks move_rank(long long from, long long to, bool value) {
    assert(0 <= from && from < size() && 0 <= to && to < size());
    if (from == to) {
      const auto [old, rank] = set_rank(from,value);
      return {old,rank,rank};
    }
    struct Step {
      Id node;
      std::uint8_t child;
    };
    // 32bit ID と8以上の非root内部分岐数から、高さは32未満。
    constexpr long long path_capacity = std::numeric_limits<Id>::digits;
    std::array<Step,path_capacity> src_path, dst_path;
    Id src = root, dst = root;
    long long l = from, r = to, old_rank = 0, new_rank = 0, depth = 0;
    while (!is_leaf(src)) {
      const auto& a = nodes[src];
      const auto& b = nodes[dst];
      const long long i = child_at(a,l), j = child_at(b,r);
      assert(depth < path_capacity);
      src_path[depth] = {src,static_cast<std::uint8_t>(i)};
      dst_path[depth] = {dst,static_cast<std::uint8_t>(j)};
      ++depth;
      l -= a.sizes[i];
      r -= b.sizes[j];
      old_rank += a.ones[i];
      new_rank += b.ones[j];
      src = a.child[i];
      dst = b.child[j];
    }
    assert(is_leaf(dst));
    auto& a = leaf(src);
    auto& b = leaf(dst);
    // 占有率保証を壊さない。構造変更の前なら探索済みの ID は捨ててよい。
    if (src != dst && (a.length <= leaf_min || b.length == leaf_capacity)) {
      const auto [old, rank] = erase_rank(from);
      return {old,rank,insert_rank(to,value)};
    }
    const bool old = a.bit(l);
    const bool forward = from < to;
    old_rank += a.rank1(l);
    // to は削除後の位置。前方への移動では旧列の to+1 の rank から削除bitを引く。
    new_rank += b.rank1(r + forward) - (forward && old);
    if (src == dst) {
      a.move(l,r,old,value);
    } else {
      a.erase(l,old);
      // 前方への移動では、異なる Leaf 内の挿入位置は旧列基準で1つ右。
      b.insert(r + forward,value);
    }
    while (depth) {
      --depth;
      const auto [u,i] = src_path[depth];
      const auto [v,j] = dst_path[depth];
      if (u == v) adjust_move(nodes[u],i,j,old,value);
      else {
        add_suffix(nodes[u],i,-1,-static_cast<long long>(old));
        add_suffix(nodes[v],j,1,value);
      }
    }
    return {old,old_rank,new_rank};
  }

  void insert(long long pos, bool value) { insert_rank(pos, value); }
  bool erase(long long pos) { return erase_rank(pos).first; }
  bool set(long long pos, bool value) { return set_rank(pos, value).first; }
  void push_back(bool value) { insert(size(), value); }
  bool pop_back() { return erase(size() - 1); }
};

/** @brief 従来の64bit prefix 版。 */
using DynamicBitVector = BasicDynamicBitVector<long long>;
/** @brief 省メモリ版。列長の上限は UINT32_MAX。 */
using DynamicBitVector32 = BasicDynamicBitVector<std::uint32_t>;
