#pragma once

#include <algorithm>
#include <cassert>
#include <optional>
#include <utility>
#include <vector>

#include <atcoder/modint>

#include "number-theory/mod-sqrt.hpp"

/**
 * @brief 非零係数が少ない形式的冪級数。結果は密な係数列として返す。
 * @tparam Mint 素数 mod の modint。
 * 同次数の項は加算し、零係数を除去する。
 *
 * @par ユースケース
 * f(x)=1-x^a-x^b のように非零係数の個数 K が小さい母関数の逆元・除算・累乗などを求める。
 * SparseFPS は (次数,係数) の列を受け取り、結果は密な係数列。K が小さければ密な FFT/NTT より有利な場合がある。
 *
 * 実装例（Verify）: `polynomial/verify/lc-inv-of-formal-power-series-sparse.cpp`、`polynomial/verify/lc-pow-of-formal-power-series-sparse.cpp`。
 */
template <class Mint = atcoder::modint998244353>
class SparseFPS {
 public:
  using Term = std::pair<long long, Mint>;

 private:
  std::vector<Term> a;

  // n<=mod の範囲で 1,...,n-1 の逆元を線形時間で構築する。
  static std::vector<Mint> inverses(long long n) {
    assert(n >= 0 && n <= Mint::mod());
    std::vector<Mint> inv(n);
    if (n > 1) inv[1] = 1;
    for (long long i = 2; i < n; ++i)
      inv[i] = -Mint(Mint::mod() / i) * inv[Mint::mod() % i];
    return inv;
  }

  // 先頭を x^lead で割った f の alpha 乗の漸化式。
  // 初項 g[shift] は呼び出し側で選ぶ（整数乗または平方根）。
  void power_recurrence(std::vector<Mint>& g, long long shift,
                        long long len, Mint alpha) const {
    const auto [lead,c] = a.front();
    const auto invs = inverses(len);
    const Mint inv0 = c.inv(), beta = alpha+Mint(1);
    // f*g' = alpha*f'*g
    for (long long i = 1; i < len; ++i) {
      Mint x = 0;
      for (long long t = 1; t < static_cast<long long>(a.size()); ++t) {
        const long long j = a[t].first-lead;
        if (j > i) break;
        x += (beta*Mint(j)-Mint(i))*a[t].second*g[shift+i-j];
      }
      g[shift+i] = x*inv0*invs[i];
    }
  }

 public:
  SparseFPS() = default;

  /**
   * @brief (次数, 係数) の列から構築する。
   * ### 計算量
   * O(K log(K+2)) 時間、O(K) 空間
   */
  explicit SparseFPS(std::vector<Term> terms) {
    std::sort(terms.begin(), terms.end(),
              [](const Term& x, const Term& y) { return x.first < y.first; });
    for (auto [d, c] : terms) {
      assert(d >= 0);
      if (!a.empty() && a.back().first == d) a.back().second += c;
      else a.emplace_back(d, c);
    }
    std::erase_if(a, [](const Term& t) { return t.second == Mint(0); });
  }

  /** @brief 昇順の非零項。 */
  const std::vector<Term>& terms() const { return a; }

  /** @brief 係数を取得する。O(log(K+2)) 時間。 */
  Mint operator[](long long d) const {
    const auto it = std::lower_bound(a.begin(), a.end(), d,
        [](const Term& t, long long x) { return t.first < x; });
    return it != a.end() && it->first == d ? it->second : Mint(0);
  }

  /**
   * @brief 密な係数列 b との積を n 項返す。
   * ### 計算量
   * O(n(K+1)) 時間、O(n) 空間（K は非零項数）
   */
  std::vector<Mint> mul_trunc(const std::vector<Mint>& b, long long n) const {
    assert(n >= 0);
    std::vector<Mint> g(n);
    for (auto [j, c] : a) {
      if (j >= n) break;
      const long long len = std::min(n - j, static_cast<long long>(b.size()));
      for (long long i = 0; i < len; ++i) g[i + j] += b[i] * c;
    }
    return g;
  }

  /**
   * @brief b / (*this) を n 項返す。
   * @pre 定数項が非零（n=0 では不要）。
   * ### 計算量
   * O(n(K+1)) 時間、O(n) 空間
   */
  std::vector<Mint> div(const std::vector<Mint>& b, long long n) const {
    assert(n >= 0);
    if (n == 0) return {};
    assert(!a.empty() && a.front().first == 0);
    const Mint inv0 = a.front().second.inv();
    std::vector<Mint> g(n);
    for (long long i = 0; i < n; ++i) {
      Mint x = i < static_cast<long long>(b.size()) ? b[i] : Mint(0);
      for (long long t = 1; t < static_cast<long long>(a.size()); ++t) {
        const auto [j, c] = a[t];
        if (j > i) break;
        x -= c * g[i - j];
      }
      g[i] = x * inv0;
    }
    return g;
  }

  /** @brief 逆元。計算量・前提は div と同じ。 */
  std::vector<Mint> inv(long long n) const { return div({Mint(1)}, n); }

  /**
   * @brief log(f) を n 項返す。
   * @pre f[0]=1、0<=n<=mod（n=0 では定数項の条件不要）。
   * ### 計算量
   * O(n(K+1)) 時間、O(n) 空間
   */
  std::vector<Mint> log(long long n) const {
    auto invs = inverses(n);
    if (n == 0) return {};
    assert((*this)[0] == Mint(1));
    std::vector<Mint> diff(n - 1);
    for (auto [j, c] : a) {
      if (j >= n) break;
      if (j > 0) diff[j - 1] = Mint(j) * c;
    }
    const auto q = div(diff, n - 1);
    std::vector<Mint> g(n);
    for (long long i = 1; i < n; ++i) g[i] = q[i - 1] * invs[i];
    return g;
  }

  /**
   * @brief exp(f) を n 項返す。
   * @pre f[0]=0、0<=n<=mod（n=0 では定数項の条件不要）。
   * ### 計算量
   * O(n(K+1)) 時間、O(n) 空間
   */
  std::vector<Mint> exp(long long n) const {
    auto invs = inverses(n);
    if (n == 0) return {};
    assert((*this)[0] == Mint(0));
    std::vector<Mint> g(n);
    g[0] = 1;
    // g'=f'g
    for (long long i = 1; i < n; ++i) {
      for (auto [j, c] : a) {
        if (j > i) break;
        g[i] += Mint(j) * c * g[i - j];
      }
      g[i] *= invs[i];
    }
    return g;
  }

  /**
   * @brief 非負整数乗 f^k を n 項返す（0^0=1）。
   * @pre k>=0、0<=n<=mod。
   * ### 計算量
   * O(n(K+1)+log(k+2)) 時間、O(n) 空間
   */
  std::vector<Mint> pow(long long k, long long n) const {
    assert(k >= 0 && n >= 0 && n <= Mint::mod());
    std::vector<Mint> g(n);
    if (n == 0) return g;
    if (k == 0) { g[0] = 1; return g; }
    if (a.empty() || a.front().first > (n - 1) / k) return g;
    const auto [lead, c] = a.front();
    const long long shift = lead * k, len = n - shift;
    g[shift] = c.pow(k);
    power_recurrence(g,shift,len,Mint(k));
    return g;
  }

  /**
   * @brief g^2=f mod x^n を満たす平方根。存在しなければ nullopt。
   * 最初の非零係数は小さい方の平方根を選び、不定な上位係数は0。
   * @pre 0<=n<=mod、奇素数mod（n=0 はmodの条件不要）。
   * ### 計算量
   * O(n(K+1)) 時間 + 定数項の mod_sqrt、O(n) 空間
   */
  std::optional<std::vector<Mint>> sqrt(long long n) const {
    assert(n >= 0 && n <= Mint::mod());
    std::vector<Mint> g(n);
    if (n == 0) return g;
    assert(Mint::mod() > 2);
    if (a.empty() || a.front().first >= n) return g;
    const auto [lead,c] = a.front();
    if (lead&1) return std::nullopt;
    const long long root = mod_sqrt(c.val(),Mint::mod());
    if (root < 0) return std::nullopt;
    const long long shift = lead/2, len = n-lead;
    g[shift] = Mint(root);
    power_recurrence(g,shift,len,Mint(2).inv());
    return g;
  }
};
