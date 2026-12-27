#pragma once

#include <algorithm>
#include <cassert>
#include <optional>
#include <type_traits>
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
 * 標準ポリシーでは inv/exp に ACL の butterfly を利用した専用経路を使う。
 * 任意mod向けの畳み込み関数を指定した場合はその制約に従う。
 * 積以外の field 演算は素数 mod を前提とする。
 * 積の計算量を M(n) = O(n log(n+2)) とする。
 *
 * @par ユースケース
 * 組合せDPを母関数に置き換え、係数を高速に求める。例えば硬貨の選び方を積や逆元で、ラベル付き構造を指数関数で表す。
 * 例えば A(x)=1-x-x^2 の A.inv(n) から Fibonacci 型の漸化式の先頭 n 項を得る。mul_trunc/log/exp/pow/sqrt は定数項・精度 n・mod の条件を確認する。
 *
 * 実装例（Verify）: `polynomial/verify/lc-inv-of-formal-power-series.cpp`、`polynomial/verify/lc-exp-of-formal-power-series.cpp`。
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

  // ACL の標準ポリシーだけを専用 NTT 経路に入れる。
  // 別の畳み込み関数や dynamic_modint には従来通り汎用演算を使う。
  static constexpr bool use_ntt = [] {
    if constexpr (atcoder::internal::is_static_modint<Mint>::value &&
                  std::is_same_v<decltype(Convolution), decltype(&fps_ntt_convolution<Mint>)>)
      return Convolution == &fps_ntt_convolution<Mint>;
    else
      return false;
  }();

  static bool ntt_supported(long long len) {
    return (Mint::mod() - 1) % len == 0;
  }

  // ACL butterfly_inv は正規化しない。長さ 2k の巡回畳み込みを使う。
  // f*g の次数 >= k には折り返しの影響がなく、g の変換を再利用できる。
  void inv_ntt_step(Self& g, long long m) const {
    const long long k = g.size(), len = 2*k, tail = m-k;
    const long long available = std::min(m, static_cast<long long>(this->size()));
    Base a(len), b(len);
    std::copy_n(this->begin(), available, a.begin());
    std::copy(g.begin(), g.end(), b.begin());
    atcoder::internal::butterfly(a);
    atcoder::internal::butterfly(b);
    for (long long i = 0; i < len; ++i) a[i] *= b[i];
    atcoder::internal::butterfly_inv(a);
    // 逆変換の正規化を最後の -1/len^2 としてまとめる。
    for (long long i = 0; i < tail; ++i) a[i] = a[k+i];
    std::fill(a.begin()+tail, a.end(), Mint(0));
    atcoder::internal::butterfly(a);
    for (long long i = 0; i < len; ++i) a[i] *= b[i];
    atcoder::internal::butterfly_inv(a);
    const Mint scale = Mint(len).inv();
    const Mint factor = -scale*scale;
    g.resize(m);
    for (long long i = 0; i < tail; ++i) g[k+i] = a[i]*factor;
  }

  // g = exp(f) mod x^k, h = 1/g mod x^k を同時に精度倍増。
  // f' g - g' は x^(k-1) で割り切れるため、高次側だけ求めればよい。
  // delta = integral((f' g-g')*h) の x^k 以上を用い、
  // g_new = g*(1+delta), h_new = h_old_extended*(1-delta)。
  void exp_ntt_step(Self& g, Self& h, const Base& inverse,
                    long long m, bool last) const {
    const long long k = g.size(), len = 2*k, tail = m-k;
    const long long available = std::min(m, static_cast<long long>(this->size()));
    const Mint scale = Mint(len).inv(), scale2 = scale*scale;
    Base a(len), b(len), w(len);
    std::copy(g.begin(), g.end(), a.begin());
    std::copy(h.begin(), h.end(), b.begin());
    for (long long i = 1; i < available; ++i) w[i-1] = (*this)[i]*Mint(i);
    atcoder::internal::butterfly(a);
    atcoder::internal::butterfly(b);
    atcoder::internal::butterfly(w);
    for (long long i = 0; i < len; ++i) w[i] *= a[i];
    atcoder::internal::butterfly_inv(w);
    // g' の次数は k-2 以下。巡回畳み込みの折り返しも k-2 以下。
    for (long long i = 0; i < tail; ++i) w[i] = w[k-1+i];
    std::fill(w.begin()+tail, w.end(), Mint(0));
    atcoder::internal::butterfly(w);
    for (long long i = 0; i < len; ++i) w[i] *= b[i];
    atcoder::internal::butterfly_inv(w);
    Base delta(last ? 0 : tail);
    for (long long i = 0; i < tail; ++i) {
      w[i] *= scale2*inverse[k+i];
      if (!last) delta[i] = w[i];
    }
    std::fill(w.begin()+tail, w.end(), Mint(0));
    atcoder::internal::butterfly(w);
    for (long long i = 0; i < len; ++i) w[i] *= a[i];
    atcoder::internal::butterfly_inv(w);
    g.resize(m);
    for (long long i = 0; i < tail; ++i) g[k+i] = w[i]*scale;
    if (last) return;

    // h_new の補正は -h*((g*h-1)/x^k + delta/x^k)。
    // g, h の変換を再利用し、逆元を最初から計算し直さない。
    for (long long i = 0; i < len; ++i) a[i] *= b[i];
    atcoder::internal::butterfly_inv(a);
    for (long long i = 0; i < tail; ++i) a[i] = a[k+i]*scale+delta[i];
    std::fill(a.begin()+tail, a.end(), Mint(0));
    atcoder::internal::butterfly(a);
    for (long long i = 0; i < len; ++i) a[i] *= b[i];
    atcoder::internal::butterfly_inv(a);
    h.resize(m);
    for (long long i = 0; i < tail; ++i) h[k+i] = -a[i]*scale;
  }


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
      if constexpr (use_ntt) {
        // 小さな端数は直接漸化式で求める（最後の倍増を避ける）。
        if (k >= 64 && m-k <= 8) {
          const Mint inv0 = g[0];
          g.resize(m);
          for (long long i = k; i < m; ++i) {
            Mint x = 0;
            const long long last = std::min(i, static_cast<long long>(this->size())-1);
            for (long long j = 1; j <= last; ++j) x += (*this)[j]*g[i-j];
            g[i] = -x*inv0;
          }
          continue;
        }
        if (k >= 64 && this->size() > 60 && ntt_supported(2*k)) {
          inv_ntt_step(g,m);
          continue;
        }
      }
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
    if constexpr (use_ntt) {
      // 専用経路はすべての倍増に必要な変換長を満たす場合のみ。
      long long len = 1;
      while (len < n) len *= 2;
      if (n >= 128 && (ntt_supported(len) ||
                       (n-len/2 <= 8 && ntt_supported(len/2)))) {
        Self g = exp(64), h = g.inv(64);
        Base inverse(n);
        inverse[1] = 1;
        const long long p = Mint::mod();
        for (long long i = 2; i < n; ++i)
          inverse[i] = -Mint(p/i)*inverse[p%i];
        while (static_cast<long long>(g.size()) < n) {
          const long long k = g.size(), m = std::min(n, 2*k);
          if (m-k <= 8) {
            g.resize(m);
            for (long long i = k; i < m; ++i) {
              Mint x = 0;
              const long long last = std::min(i, static_cast<long long>(this->size())-1);
              for (long long j = 1; j <= last; ++j) x += Mint(j)*(*this)[j]*g[i-j];
              g[i] = x*inverse[i];
            }
          } else {
            exp_ntt_step(g,h,inverse,m,m==n);
          }
        }
        return g;
      }
    }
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

