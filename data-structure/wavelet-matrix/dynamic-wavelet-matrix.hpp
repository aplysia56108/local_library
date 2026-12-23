#pragma once

#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__AVX2__)
#pragma push_macro("int")
#undef int
#include <immintrin.h>
#pragma pop_macro("int")
#endif

#include "data-structure/bit-vector/dynamic-bit-vector.hpp"

namespace dynamic_wavelet_matrix_detail {

// 公開 API の long long に全値を損失なく変換できる整数型に限定する。
template <class T>
concept DomainInteger = std::is_integral_v<T> &&
    (std::numeric_limits<T>::digits <= std::numeric_limits<long long>::digits);

template <DomainInteger T>
inline constexpr long long domain_min = static_cast<long long>(std::numeric_limits<T>::lowest());
template <DomainInteger T>
inline constexpr long long domain_max = static_cast<long long>(std::numeric_limits<T>::max());

}  // namespace dynamic_wavelet_matrix_detail

/**
 * @brief 挿入・削除・点更新に対応する整数列の Wavelet Matrix。
 * @details 値域 [lo, hi] を構築時に固定する。既定は Value の全域。
 * 添字・順位は0-indexed、区間は半開区間 [l,r)。
 * 値域内の差を符号なし整数で表現し、高位bitから DynamicBitVector で管理する。
 * @tparam Value 値域を指定する整数型。既定は long long。全値が long long に収まること。
 * @tparam PrefixBits 各層の Internal の prefix のビット数。32 (既定) または 64。
 * 32bit 版は列長が UINT32_MAX 以下。
 * Value と PrefixBits は独立。公開 API の値・しきい値・添字は long long。
 * 列長の上限超過は std::length_error。
 *
 * ### 計算量
 * N = 要素数、B = bit_width(hi-lo)（差は符号なし整数で計算、0 <= B <= 64）。
 * 構築 O(N(B+1))、各クエリ・更新 O(1+B log(N+2))（Pool 拡張は償却）。
 * 使用中のノードのメモリ O((N+1)B+1) ビット、一時メモリ O(N) ワード。
 * 各層の Pool の容量は過去の最大ノード数にも依存する。
 */
template <dynamic_wavelet_matrix_detail::DomainInteger Value = long long,
          long long PrefixBits = 32>
class DynamicWaveletMatrix {
  static_assert(PrefixBits == 32 || PrefixBits == 64);
  using U = std::uint64_t;
  std::vector<DynamicBitVector<PrefixBits>> levels;
  long long N = 0;
  static constexpr long long domain_lo = dynamic_wavelet_matrix_detail::domain_min<Value>;
  static constexpr long long domain_hi = dynamic_wavelet_matrix_detail::domain_max<Value>;
  long long lo = domain_lo;
  long long hi = domain_hi;
  long long B = std::bit_width(static_cast<U>(domain_hi) - static_cast<U>(domain_lo));

  U encode(long long x) const {
    return static_cast<U>(x) - static_cast<U>(lo);
  }
  long long decode(U x) const {
    return std::bit_cast<long long>(x + static_cast<U>(lo));
  }

  void check_range([[maybe_unused]] long long l,
                   [[maybe_unused]] long long r) const {
    assert(0 <= l && l <= r && r <= N);
  }
  void check_value([[maybe_unused]] long long x) const {
    assert(lo <= x && x <= hi);
  }
  // 空列では層の確保を遅延できる。ムーブ元の再利用にも対応する。
  void ensure_levels() {
    if (levels.empty()) levels.resize(B);
  }

  static long long mapped(long long pos, bool bit, long long rank1,
                          long long zeros) {
    return bit ? zeros + rank1 : pos - rank1;
  }

 public:
  /** @brief 空列。値域は Value の全域。 */
  DynamicWaveletMatrix() = default;

  /** @brief 空列。値域を両端含む [lower,upper] に固定する。 */
  DynamicWaveletMatrix(long long lower, long long upper)
      : lo(lower), hi(upper), B(std::bit_width(encode(upper))) {
    assert(domain_lo <= lo && lo <= hi && hi <= domain_hi);
  }

  /** @brief 初期列から構築する。値域は Value の全域（将来の更新も許す）。 */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = long long>
  explicit DynamicWaveletMatrix(const std::vector<Input>& a) {
    assign(a);
  }

  /** @brief 初期列と値域 [lower,upper] を指定して構築する。 */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = long long>
  DynamicWaveletMatrix(const std::vector<Input>& a,
                       long long lower, long long upper)
      : DynamicWaveletMatrix(lower, upper) {
    assign(a);
  }

  DynamicWaveletMatrix(const DynamicWaveletMatrix&) = default;
  DynamicWaveletMatrix& operator=(const DynamicWaveletMatrix&) = default;
  DynamicWaveletMatrix(DynamicWaveletMatrix&& other) noexcept
      : levels(std::move(other.levels)), N(std::exchange(other.N, 0)),
        lo(other.lo), hi(other.hi), B(other.B) {
    other.levels.clear();
  }
  DynamicWaveletMatrix& operator=(DynamicWaveletMatrix&& other) noexcept {
    swap(*this, other);
    return *this;
  }

  friend void swap(DynamicWaveletMatrix& a, DynamicWaveletMatrix& b) noexcept {
    using std::swap;
    swap(a.levels, b.levels);
    swap(a.N, b.N);
    swap(a.lo, b.lo);
    swap(a.hi, b.hi);
    swap(a.B, b.B);
  }

  long long size() const { return N; }
  bool empty() const { return N == 0; }
  long long bit_width() const { return B; }

  /** @brief 値域は変えず全要素を削除する。各 Pool の容量は維持する。 */
  void clear() {
    for (auto& d : levels) d.clear();
    N = 0;
  }

  /**
   * @brief 値域を変えずに初期列を構築し直す。
   *
   * ### 計算量
   * O(N(B+1)) 時間、O(N) ワードの一時メモリ。
   */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = long long>
  void assign(const std::vector<Input>& a) {
    if constexpr (PrefixBits == 32) {
      if (a.size() > std::numeric_limits<std::uint32_t>::max())
        throw std::length_error("DynamicWaveletMatrix: 32-bit prefix length exceeds UINT32_MAX");
    }
    for (auto x : a) check_value(x);
    if (a.empty()) {
      clear();
      return;
    }
    N = static_cast<long long>(a.size());
    if (B == 0) return;
    ensure_levels();
    auto build = [&]<class Key>() {
      std::vector<Key> v(N), tmp(N);
      std::vector<U> packed(1 + (N - 1) / 64);
      for (long long i = 0; i < N; ++i) v[i] = static_cast<Key>(encode(a[i]));
      for (long long b = B; b-- > 0;) {
        // vector<bool> の proxy を経由せず、64bit 単位で直接詰める。
        const Key bit_mask = Key{1} << b;
        long long i = 0;
#if defined(__AVX2__)
        if constexpr (sizeof(Key) == 4) {
          // 32bit値の対象bitを符号bitへ移し、8値ずつ取得する。
          const auto shift = _mm_cvtsi64_si128(31-b);
          for (; i + 64 <= N; i += 64) {
            U word = 0;
            for (long long j = 0; j < 64; j += 8) {
              const auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(v.data()+i+j));
              const auto bits = _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_sll_epi32(x,shift)));
              word |= U(bits) << j;
            }
            packed[i / 64] = word;
          }
        } else
#endif
        {
          for (; i + 64 <= N; i += 64) {
            U word = 0;
            for (long long j = 0; j < 64; ++j)
              word |= U((v[i + j] & bit_mask) != 0) << j;
            packed[i / 64] = word;
          }
        }
        if (i < N) {
          U word = 0;
          for (long long j = 0; j < N - i; ++j)
            word |= U((v[i + j] & bit_mask) != 0) << j;
          packed[i / 64] = word;
        }
        auto& d = levels[b];
        d.assign_packed(packed, N);
        if (b == 0) break;
        // 0/1 の書き込み位置を個別に保持し、間接的な pos[bit] の更新を避ける。
        long long p0 = 0, p1 = d.count0();
        for (Key x : v) {
          const bool bit = (x & bit_mask) != 0;
          tmp[bit ? p1 : p0] = x;
          p0 += !bit;
          p1 += bit;
        }
        v.swap(tmp);
      }
    };
#if defined(__AVX2__)
    // 32bit以内の値域では構築中の値を32bitに収める。保存形式・公開APIは不変。
    if (B <= 32) {
      build.template operator()<std::uint32_t>();
      return;
    }
#endif
    build.template operator()<U>();
  }

  /** @brief i 番目の要素。 */
  long long operator[](long long i) const {
    assert(0 <= i && i < N);
    U x = 0;
    for (long long b = B; b-- > 0;) {
      const auto& d = levels[b];
      const auto [bit, rank] = d.access_rank(i);
      if (bit) x |= U{1} << b;
      i = mapped(i, bit, rank, d.count0());
    }
    return decode(x);
  }

  /** @brief [l,r) の小さい方から k 番目（0 <= k < r-l）。 */
  long long kth(long long l, long long r, long long k) const {
    check_range(l, r);
    assert(0 <= k && k < r - l);
    U x = 0;
    for (long long b = B; b-- > 0;) {
      const auto& d = levels[b];
      const auto [i, j] = d.rank1_pair(l, r);
      const auto z = (r - l) - (j - i);
      if (k < z) {
        l -= i;
        r -= j;
      } else {
        k -= z;
        x |= U{1} << b;
        const auto mid = d.count0();
        l = mid + i;
        r = mid + j;
      }
    }
    return decode(x);
  }

  /** @brief [l,r) の大きい方から k 番目。 */
  long long kth_largest(long long l, long long r, long long k) const {
    check_range(l, r);
    assert(0 <= k && k < r - l);
    return kth(l, r, r - l - 1 - k);
  }

  /** @brief [l,r) の x と等しい要素数。x が値域外なら 0。 */
  long long count(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r || x < lo || hi < x) return 0;
    const U v = encode(x);
    for (long long b = B; b-- > 0 && l < r;) {
      const auto& d = levels[b];
      const auto [i, j] = d.rank1_pair(l, r);
      if ((v >> b) & U{1}) {
        const auto mid = d.count0();
        l = mid + i;
        r = mid + j;
      } else {
        l -= i;
        r -= j;
      }
    }
    return r - l;
  }

  /** @brief [l,r) の x 未満の要素数。 */
  long long less(long long l, long long r, long long x) const {
    check_range(l, r);
    if (l == r || x <= lo) return 0;
    if (hi < x) return r - l;
    const U v = encode(x);
    long long result = 0;
    for (long long b = B; b-- > 0 && l < r;) {
      const auto& d = levels[b];
      const auto [i, j] = d.rank1_pair(l, r);
      if ((v >> b) & U{1}) {
        result += (r - l) - (j - i);
        const auto mid = d.count0();
        l = mid + i;
        r = mid + j;
      } else {
        l -= i;
        r -= j;
      }
    }
    return result;
  }

  /** @brief [l,r) の x 以下の要素数。 */
  long long less_equal(long long l, long long r, long long x) const {
    check_range(l, r);
    if (x >= hi) return r - l;
    return less(l, r, x + 1);  // x < hi なのでオーバーフローしない。
  }

  long long greater(long long l, long long r, long long x) const {
    return (r - l) - less_equal(l, r, x);
  }
  long long greater_equal(long long l, long long r, long long x) const {
    return (r - l) - less(l, r, x);
  }

  /** @brief [l,r) の x 以上 y 未満の要素数。x >= y なら 0。 */
  long long freq(long long l, long long r, long long x, long long y) const {
    check_range(l, r);
    return x < y ? less(l, r, y) - less(l, r, x) : 0;
  }

  long long min(long long l, long long r) const { return kth(l, r, 0); }
  long long max(long long l, long long r) const { return kth_largest(l, r, 0); }

  /**
   * @brief pos の直前に x を挿入する（0 <= pos <= N、lo <= x <= hi）。
   *
   * ### 計算量
   * O(1+B log(N+2)) 償却。各層の insert_rank で挿入と rank を融合する。
   */
  void insert(long long pos, long long x) {
    assert(0 <= pos && pos <= N);
    if constexpr (PrefixBits == 32) {
      if (N == std::numeric_limits<std::uint32_t>::max())
        throw std::length_error("DynamicWaveletMatrix: 32-bit prefix length exceeds UINT32_MAX");
    }
    check_value(x);
    ensure_levels();
    const U v = encode(x);
    for (long long b = B; b-- > 0;) {
      auto& d = levels[b];
      const bool bit = (v >> b) & U{1};
      const auto mid = d.count0();
      const auto rank = d.insert_rank(pos, bit);
      pos = mapped(pos, bit, rank, mid);
    }
    ++N;
  }

  /** @brief pos の要素を削除し、削除した値を返す。 */
  long long erase(long long pos) {
    assert(0 <= pos && pos < N);
    U v = 0;
    for (long long b = B; b-- > 0;) {
      auto& d = levels[b];
      const auto mid = d.count0();
      const auto [bit, rank] = d.erase_rank(pos);
      if (bit) v |= U{1} << b;
      pos = mapped(pos, bit, rank, mid);
    }
    --N;
    return decode(v);
  }

  /**
   * @brief pos の要素を x に更新し、更新前の値を返す。
   * @details 各層で旧位置と新位置を追跡する。同じ位置なら set_rank、
   * 異なる位置なら move_rank で削除と挿入の探索・更新を融合する。
   * 新位置は削除後の列への挿入位置となる。
   *
   * ### 計算量
   * O(1+B log(N+2)) 償却。旧値の取得も更新と融合して行う。
   */
  long long set(long long pos, long long x) {
    assert(0 <= pos && pos < N);
    check_value(x);
    const U v = encode(x);
    U old = 0;
    long long old_pos = pos, new_pos = pos;
    for (long long b = B; b-- > 0;) {
      auto& d = levels[b];
      const bool bit = (v >> b) & U{1};
      const auto old_mid = d.count0();
      if (old_pos == new_pos) {
        const auto [old_bit, rank] = d.set_rank(old_pos, bit);
        if (old_bit) old |= U{1} << b;
        old_pos = mapped(old_pos, old_bit, rank, old_mid);
        new_pos = mapped(new_pos, bit, rank, d.count0());
      } else {
        const auto [old_bit, old_rank, new_rank] = d.move_rank(old_pos,new_pos,bit);
        if (old_bit) old |= U{1} << b;
        old_pos = mapped(old_pos, old_bit, old_rank, old_mid);
        new_pos = mapped(new_pos, bit, new_rank, old_mid - !old_bit);
      }
    }
    return decode(old);
  }

  void push_back(long long x) { insert(N, x); }
  long long pop_back() { return erase(N - 1); }
};
