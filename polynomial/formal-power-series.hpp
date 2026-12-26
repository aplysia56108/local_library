#pragma once

#include <algorithm>
#include <cassert>
#include <optional>
#include <utility>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

#include "number-theory/mod-sqrt.hpp"

/**
 * @brief FPS の標準畳み込みバックエンド（ACL NTT）。
 */
template <class Mint>
inline std::vector<Mint> fps_ntt_convolution(std::vector<Mint> a,
                                             std::vector<Mint> b) {
  return atcoder::convolution(std::move(a), std::move(b));
}

/**
 * @brief 形式的冪級数と多項式。
 * @tparam Mint 素数 mod の modint（既定は ACL modint998244353）。
 * @tparam Convolution 係数列2つから全畳み込みを返す関数（既定は ACL NTT）。
 *
 * 係数は昇順。存在しない高次係数は0とみなす。
 * inv/log/exp/pow/sqrt は指定精度 n の係数をちょうど n 個返す。
 * 既定の積は ACL convolution（短い場合は直接計算）。
 * NTT の必要長が mod-1 を割り切ることが前提。
 * 任意mod向けの畳み込み関数を指定した場合はその制約に従う。
 * 積以外の field 演算は素数 mod を前提とする。
 * 積の計算量を M(n) = O(n log(n+2)) とする。
 */
template <class Mint = atcoder::modint998244353,
          auto Convolution = fps_ntt_convolution<Mint>>
class FormalPowerSeries : public std::vector<Mint> {
  using Base = std::vector<Mint>;
  using Self = FormalPowerSeries;

  long long precision(long long n) const {
    assert(n >= -1);
    return n == -1 ? static_cast<long long>(this->size()) : n;
  }

  Mint constant() const { return this->empty() ? Mint{} : (*this)[0]; }

 public:
  using Base::Base;
  using io_via_val = void;
  FormalPowerSeries() = default;
  explicit FormalPowerSeries(Base a) : Base(std::move(a)) {}
  const Base& val() const { return *this; }

  /** @brief x^n 以上を切り捨て、不足する係数は0で埋める。O(n)。 */
  Self pre(long long n) const {
    assert(n >= 0);
    const long long len = std::min(n, static_cast<long long>(this->size()));
    Self a(this->begin(), this->begin() + len);
    a.resize(n);
    return a;
  }

  /** @brief 多項式として末尾の0を除く（ゼロ多項式は空列）。 */
  Self& trim() {
    while (!this->empty() && this->back() == Mint{}) this->pop_back();
    return *this;
  }

  /** @brief x^k 倍する。O(N+k)。 */
  Self shift_left(long long k) const {
    assert(k >= 0);
    Self a(k);
    a.insert(a.end(), this->begin(), this->end());
    return a;
  }

  /** @brief 先頭 k 係数を取り除く。O(max(N-k,0)+1)。 */
  Self shift_right(long long k) const {
    assert(k >= 0);
    k = std::min(k, static_cast<long long>(this->size()));
    return Self(this->begin() + k, this->end());
  }

  /** @brief 加減算・スカラー乗除算。O(max(N,M))。 */
  Self& operator+=(const Self& b) {
    if (this->size() < b.size()) this->resize(b.size());
    for (std::size_t i = 0; i < b.size(); ++i) (*this)[i] += b[i];
    return *this;
  }
  Self& operator-=(const Self& b) {
    if (this->size() < b.size()) this->resize(b.size());
    for (std::size_t i = 0; i < b.size(); ++i) (*this)[i] -= b[i];
    return *this;
  }
  Self& operator+=(Mint x) {
    if (this->empty()) this->resize(1);
    (*this)[0] += x;
    return *this;
  }
  Self& operator-=(Mint x) { return *this += -x; }
  Self& operator*=(Mint x) {
    for (auto& v : *this) v *= x;
    return *this;
  }
  Self& operator/=(Mint x) {
    assert(x != Mint{});
    return *this *= x.inv();
  }
  Self operator-() const {
    Self a = *this;
    for (auto& x : a) x = -x;
    return a;
  }
  friend Self operator+(Self a, const Self& b) { return a += b; }
  friend Self operator-(Self a, const Self& b) { return a -= b; }
  friend Self operator+(Self a, Mint b) { return a += b; }
  friend Self operator+(Mint a, Self b) { return b += a; }
  friend Self operator-(Self a, Mint b) { return a -= b; }
  friend Self operator-(Mint a, Self b) { return (-b) += a; }
  friend Self operator*(Self a, Mint b) { return a *= b; }
  friend Self operator*(Mint a, Self b) { return b *= a; }
  friend Self operator/(Self a, Mint b) { return a /= b; }

  /**
   * @brief 積の先頭 n 係数（不足分は0）。
   * ### 計算量
   * O(M(n)) 時間、O(n) 空間
   */
  Self mul_trunc(const Self& b, long long n) const {
    assert(n >= 0);
    const long long l = std::min(n, static_cast<long long>(this->size()));
    const long long r = std::min(n, static_cast<long long>(b.size()));
    if (l == 0 || r == 0) return Self(n);
    if (std::min(l, r) <= 60) {
      Self res(n);
      for (long long i = 0; i < l; ++i)
        for (long long j = 0; j < r && j < n - i; ++j)
          res[i+j] += (*this)[i] * b[j];
      return res;
    }
    Base a(this->begin(), this->begin() + l);
    Base c(b.begin(), b.begin() + r);
    Self res(Convolution(std::move(a), std::move(c)));
    res.resize(n);
    return res;
  }

  /** @brief 多項式の積。O(M(N+M))。空列との積は空。 */
  Self& operator*=(const Self& b) {
    if (this->empty() || b.empty()) {
      this->clear();
      return *this;
    }
    return *this = mul_trunc(b, this->size() + b.size() - 1);
  }
  friend Self operator*(Self a, const Self& b) { return a *= b; }

  /** @brief 微分。O(N)。 */
  Self diff() const {
    if (this->empty()) return {};
    const long long n = this->size();
    Self a(n - 1);
    for (long long i = 1; i < n; ++i) a[i-1] = (*this)[i] * Mint(i);
    return a;
  }

  /** @brief 積分（定数項0）。O(N)。N < mod が必要。 */
  Self integral() const {
    const long long n = this->size(), p = Mint::mod();
    assert(n < p);
    Self a(n + 1);
    if (n == 0) return a;
    // 素数 mod で 1..n の逆元を線形時間で計算する。
    Base inverse(n + 1);
    inverse[1] = Mint(1);
    for (long long i = 2; i <= n; ++i)
      inverse[i] = -Mint(p / i) * inverse[p % i];
    for (long long i = 0; i < n; ++i) a[i+1] = (*this)[i] * inverse[i+1];
    return a;
  }

  /**
   * @brief 逆元 mod x^n（定数項が非零）。
   * ### 計算量
   * O(M(n)) 時間、O(n) 空間
   */
  Self inv(long long n = -1) const {
    n = precision(n);
    if (n == 0) return {};
    assert(constant() != Mint{});
    Self g{constant().inv()};
    while (static_cast<long long>(g.size()) < n) {
      const long long k = g.size(), m = std::min(n, k + k);
      // f*g == 1 mod x^k。誤差の高次側だけを使って補正する。
      auto error = mul_trunc(g, m).shift_right(k);
      const auto correction = g.mul_trunc(error, m - k);
      g.resize(m);
      for (long long i = k; i < m; ++i) g[i] = -correction[i-k];
    }
    return g;
  }

  /** @brief log(f) mod x^n（f[0]=1、n<=mod）。O(M(n))。 */
  Self log(long long n = -1) const {
    n = precision(n);
    if (n == 0) return {};
    assert(constant() == Mint(1) && n <= Mint::mod());
    return pre(n).diff().mul_trunc(inv(n), n-1).integral();
  }

  /** @brief exp(f) mod x^n（f[0]=0、n<=mod）。O(M(n))。 */
  Self exp(long long n = -1) const {
    n = precision(n);
    if (n == 0) return {};
    assert(constant() == Mint{} && n <= Mint::mod());
    Self g{Mint(1)};
    while (static_cast<long long>(g.size()) < n) {
      const long long m = std::min(n, 2 * static_cast<long long>(g.size()));
      auto delta = pre(m) - g.log(m);
      delta[0] += Mint(1);
      g = g.mul_trunc(delta, m);
    }
    return g;
  }

  /**
   * @brief f^k mod x^n（k>=0、n<=mod）。0^0 は1。
   * ### 計算量
   * O(M(n)+log(k+1))
   */
  Self pow(long long k, long long n = -1) const {
    n = precision(n);
    assert(k >= 0 && n <= Mint::mod());
    if (n == 0) return {};
    if (k == 0) return Self{Mint(1)}.pre(n);
    const long long len = std::min(n, static_cast<long long>(this->size()));
    long long lead = 0;
    while (lead < len && (*this)[lead] == Mint{}) ++lead;
    if (lead == len || lead > (n - 1) / k) return Self(n);
    const long long shift = lead * k;
    const Mint c = (*this)[lead];
    const long long need = n - shift;
    const long long available = std::min(need, static_cast<long long>(this->size()) - lead);
    Self h(this->begin() + lead, this->begin() + lead + available);
    h.resize(need);
    h /= c;
    h = (h.log(n-shift) * Mint(k)).exp(n-shift) * c.pow(k);
    return h.shift_left(shift);
  }

  /**
   * @brief 平方根 mod x^n（奇素数 mod）。解なしなら nullopt。
   * 最初の非零係数の平方根は mod_sqrt の小さい解を選ぶ。
   * 高次の自由係数は0とする。
   * ### 計算量
   * O(M(n)) + 定数項の平方根計算
   */
  std::optional<Self> sqrt(long long n = -1) const {
    n = precision(n);
    if (n == 0) return Self{};
    assert(Mint::mod() > 2);
    const long long len = std::min(n, static_cast<long long>(this->size()));
    long long lead = 0;
    while (lead < len && (*this)[lead] == Mint{}) ++lead;
    if (lead == len) return Self(n);
    if (lead % 2 != 0) return std::nullopt;
    const long long root = mod_sqrt((*this)[lead].val(), Mint::mod());
    if (root == -1) return std::nullopt;
    const long long target = n - lead;
    const long long available = len - lead;
    Self f(this->begin() + lead, this->begin() + lead + available);
    f.resize(target);
    const Mint half = Mint(2).inv();
    Self g{Mint(root)};
    while (static_cast<long long>(g.size()) < target) {
      const long long m = std::min(target, 2 * static_cast<long long>(g.size()));
      g = (g.pre(m) + f.mul_trunc(g.inv(m), m)) * half;
    }
    return g.shift_left(lead/2).pre(n);
  }

  /**
   * @brief 多項式除算の商・余り（上位0係数を除いた形）。
   * b は零多項式でないこと。
   * ### 計算量
   * O(M(N+M)) 時間、O(N+M) 空間
   */
  std::pair<Self, Self> divmod(Self b) const {
    Self a = *this;
    a.trim(); b.trim();
    assert(!b.empty());
    if (a.size() < b.size()) return {Self{}, std::move(a)};
    const long long k = a.size() - b.size() + 1;
    Self ar(a.rbegin(), a.rend()), br(b.rbegin(), b.rend());
    Self q = ar.mul_trunc(br.inv(k), k);
    std::reverse(q.begin(), q.end());
    Self r = a - q * b;
    r.resize(b.size() - 1);
    q.trim(); r.trim();
    return {std::move(q), std::move(r)};
  }

  Self& operator/=(const Self& b) { return *this = divmod(b).first; }
  Self& operator%=(const Self& b) { return *this = divmod(b).second; }
  friend Self operator/(const Self& a, const Self& b) { return a.divmod(b).first; }
  friend Self operator%(const Self& a, const Self& b) { return a.divmod(b).second; }

  /** @brief Horner 法で f(x) を評価する。O(N)。 */
  Mint eval(Mint x) const {
    Mint y{};
    for (auto it = this->rbegin(); it != this->rend(); ++it) y = y * x + *it;
    return y;
  }
};

template <class Mint = atcoder::modint998244353,
          auto Convolution = fps_ntt_convolution<Mint>>
using FPS = FormalPowerSeries<Mint, Convolution>;

