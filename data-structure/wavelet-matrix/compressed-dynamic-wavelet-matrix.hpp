#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

#include "data-structure/wavelet-matrix/dynamic-wavelet-matrix.hpp"

/**
 * @brief 将来使うキーを事前に登録する座標圧縮版 Dynamic Wavelet Matrix。
 * @details 値域は固定された universe の異なる値（昇順）。insert / set する
 * 値は登録済みであること。クエリのしきい値は未登録でもよい。
 * 1引数の構築では初期列の値を universe とする。
 * @tparam Value 登録可能な値域を指定する整数型。既定は long long。
 * @tparam PrefixBits 内部 prefix のビット数。32 (既定) または 64。
 * 32bit 版は列長が UINT32_MAX 以下。層数は登録キー数で決まる。
 * 添字・順位・個数は long long。値としきい値は通常版と同じ value_type。
 *
 * ### 計算量
 * K = 登録キーの個数、B = ceil(log2(K))（K <= 1 なら0）。
 * 構築 O(M log(M+2)+N(B+1))（M = universe の入力長）、
 * クエリ・更新 O((B+1) log(N+2)) 償却（値から順位への変換を含む上界）。
 * 使用中のメモリ O(K) ワード + O((N+1)B+1) ビット。
 *
 * @par ユースケース
 * 更新で登場し得る値が事前に分かる可変長列で、区間順位・頻度・閾値検索を行う。
 * 初期値だけでなく全更新値を universe へ登録する。値域が広くても圧縮できるが、未知の値が後から来るなら非圧縮の DynamicWaveletMatrix。
 *
 * 実装例（Verify）: `data-structure/wavelet-matrix/verify/lc_point_set_range_frequency_compressed.cpp`。
 */
template <dynamic_wavelet_matrix_detail::DomainInteger Value = long long,
          long long PrefixBits = 32>
class CompressedDynamicWaveletMatrix {
 public:
  using value_type = dynamic_wavelet_matrix_detail::ApiValue<Value>;

 private:
  static_assert(PrefixBits == 32 || PrefixBits == 64);
  std::vector<value_type> values;
  // 圧縮後の順位は Value の値域とは独立。
  DynamicWaveletMatrix<long long, PrefixBits> wm{0, 0};

  template <dynamic_wavelet_matrix_detail::DomainInteger Input>
  static std::vector<value_type> normalize(const std::vector<Input>& input) {
    assert(std::all_of(input.begin(), input.end(), [](auto x) {
      return !dynamic_wavelet_matrix_detail::integer_less(x, dynamic_wavelet_matrix_detail::domain_min<Value>) &&
             !dynamic_wavelet_matrix_detail::integer_less(dynamic_wavelet_matrix_detail::domain_max<Value>, x);
    }));
    std::vector<value_type> a(input.begin(), input.end());
    std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end()), a.end());
    // universe の重複が多い場合も対応表を O(K) ワードにする。
    return std::vector<value_type>(a.begin(), a.end());
  }
  long long lower_index(value_type x) const {
    return std::lower_bound(values.begin(), values.end(), x) - values.begin();
  }
  long long upper_index(value_type x) const {
    return std::upper_bound(values.begin(), values.end(), x) - values.begin();
  }
  long long index_of(value_type x) const {
    const auto p = lower_index(x);
    assert(p < static_cast<long long>(values.size()) && values[p] == x);
    return p;
  }
  long long last_index() const {
    return values.empty() ? 0 : static_cast<long long>(values.size()) - 1;
  }
  template <dynamic_wavelet_matrix_detail::DomainInteger Input>
  std::vector<long long> compress(const std::vector<Input>& a) const {
    std::vector<long long> result;
    result.reserve(a.size());
    for (auto x : a) {
      assert(!dynamic_wavelet_matrix_detail::integer_less(x, dynamic_wavelet_matrix_detail::domain_min<Value>) &&
             !dynamic_wavelet_matrix_detail::integer_less(dynamic_wavelet_matrix_detail::domain_max<Value>, x));
      result.push_back(index_of(static_cast<value_type>(x)));
    }
    return result;
  }
  void check_range([[maybe_unused]] long long l,
                   [[maybe_unused]] long long r) const {
    assert(0 <= l && l <= r && r <= size());
  }

 public:
  CompressedDynamicWaveletMatrix() = default;
  /** @brief 初期列 a に含まれる値だけを登録して構築する。 */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = value_type>
  explicit CompressedDynamicWaveletMatrix(const std::vector<Input>& a)
      : CompressedDynamicWaveletMatrix(a, a) {}

  /** @brief 初期列 a と将来使用する全ての値 universe を指定する。 */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = value_type,
            dynamic_wavelet_matrix_detail::DomainInteger Universe = value_type>
  CompressedDynamicWaveletMatrix(const std::vector<Input>& a,
                                 const std::vector<Universe>& universe)
      : values(normalize(universe)), wm(compress(a), 0, last_index()) {}

  CompressedDynamicWaveletMatrix(const CompressedDynamicWaveletMatrix&) = default;
  CompressedDynamicWaveletMatrix& operator=(const CompressedDynamicWaveletMatrix&) = default;
  CompressedDynamicWaveletMatrix(CompressedDynamicWaveletMatrix&& other) noexcept
      : CompressedDynamicWaveletMatrix() {
    swap(*this, other);
  }
  CompressedDynamicWaveletMatrix& operator=(CompressedDynamicWaveletMatrix&& other) noexcept {
    swap(*this, other);
    return *this;
  }
  friend void swap(CompressedDynamicWaveletMatrix& a,
                   CompressedDynamicWaveletMatrix& b) noexcept {
    using std::swap;
    swap(a.values, b.values);
    swap(a.wm, b.wm);
  }

  long long size() const { return wm.size(); }
  bool empty() const { return wm.empty(); }
  long long bit_width() const { return wm.bit_width(); }

  /** @brief x が登録された値かを返す。 */
  bool registered(value_type x) const { return std::binary_search(values.begin(), values.end(), x); }
  /** @brief 登録済みの universe を維持して空列にする。 */
  void clear() { wm.clear(); }
  /** @brief universe を維持して再構築する。 */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = value_type>
  void assign(const std::vector<Input>& a) { wm.assign(compress(a)); }
  /** @brief universe も指定し直して再構築する。 */
  template <dynamic_wavelet_matrix_detail::DomainInteger Input = value_type,
            dynamic_wavelet_matrix_detail::DomainInteger Universe = value_type>
  void assign(const std::vector<Input>& a, const std::vector<Universe>& universe) {
    CompressedDynamicWaveletMatrix tmp(a, universe);
    swap(*this, tmp);
  }

  value_type operator[](long long i) const { return values[wm[i]]; }
  value_type kth(long long l, long long r, long long k) const {
    return values[wm.kth(l, r, k)];
  }
  value_type kth_largest(long long l, long long r, long long k) const {
    return values[wm.kth_largest(l, r, k)];
  }
  value_type min(long long l, long long r) const { return kth(l, r, 0); }
  value_type max(long long l, long long r) const { return kth_largest(l, r, 0); }

  long long count(long long l, long long r, value_type x) const {
    check_range(l, r);
    if (l == r) return 0;
    const auto p = lower_index(x);
    if (p == static_cast<long long>(values.size()) || values[p] != x) return 0;
    return wm.count(l, r, p);
  }
  long long less(long long l, long long r, value_type x) const {
    return wm.less(l, r, lower_index(x));
  }
  long long less_equal(long long l, long long r, value_type x) const {
    return wm.less(l, r, upper_index(x));
  }
  long long greater(long long l, long long r, value_type x) const {
    return (r - l) - less_equal(l, r, x);
  }
  long long greater_equal(long long l, long long r, value_type x) const {
    return (r - l) - less(l, r, x);
  }
  long long freq(long long l, long long r, value_type x, value_type y) const {
    check_range(l, r);
    return x < y ? wm.freq(l, r, lower_index(x), lower_index(y)) : 0;
  }

  void insert(long long pos, value_type x) { wm.insert(pos, index_of(x)); }
  value_type erase(long long pos) { return values[wm.erase(pos)]; }
  value_type set(long long pos, value_type x) { return values[wm.set(pos, index_of(x))]; }
  void push_back(value_type x) { insert(size(), x); }
  value_type pop_back() { return erase(size() - 1); }
};
