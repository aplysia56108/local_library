#pragma once

#include <cassert>
#include <cmath>
#include <numeric>
#include <unordered_map>

/**
 * @brief a^x ≡ b (mod m) を満たす最小の非負整数 x を求める。
 * @param a 底（負数も可）
 * @param b 目標値（負数も可）
 * @param m 法（1 <= m）
 * @return 最小の非負整数解。解が存在しなければ -1。
 *
 * 拡張 Baby-step Giant-step により gcd(a, m) != 1 の場合にも対応する。
 * a^0 = 1（0^0 も 1）とする。法が 1 のときは常に 0 を返す。
 * 64bit 整数の法に対応するが、実行可能な範囲は計算量に依存する。
 *
 * ### 計算量
 * 期待時間 O(sqrt(m))、空間 O(sqrt(m))（ハッシュテーブルを使用）。
 *
 * @par ユースケース
 * 合同式 a^x≡b (mod m) を満たす最小の非負指数を探す問題に使う。
 * 乗法位数が未知の周期問題や、繰り返し乗算で目標状態へ到達する時刻を求める用途。法と時間・メモリ制約を確認する。
 *
 * 実装例（Verify）: `number-theory/verify/lc-discrete_logarithm_mod.cpp`。
 */
inline long long discrete_logarithm(long long a, long long b, long long m) {
  assert(m > 0);
  if (m == 1) return 0;
  a %= m;
  b %= m;
  if (a < 0) a += m;
  if (b < 0) b += m;

  // 両引数は [0, m)。32bit の法では 64bit 乗算だけで計算できる。
  const auto mul = [&m](long long x, long long y) -> long long {
    if (m <= (1LL << 32))
      return static_cast<unsigned long long>(x) * y % m;
    return static_cast<__int128>(x) * y % m;
  };

  // k * a^(x - offset) ≡ b (mod m) を保って共通因子を除く。
  long long k = 1, offset = 0;
  while (true) {
    if (k == b) return offset;
    const long long g = std::gcd(a, m);
    if (g == 1) break;
    if (b % g != 0) return -1;
    b /= g;
    m /= g;
    ++offset;
    k = mul(k % m, a / g);
    a %= m;
  }

  // ここでは a と k はともに m と互いに素。
  if (std::gcd(b, m) != 1) return -1;
  if (mul(k, a) == b) return offset + 1;

  // s = ceil(sqrt(m))。浮動小数点の丸め誤差を整数演算で補正する。
  long long s = std::sqrt(static_cast<long double>(m));
  while (static_cast<__int128>(s) * s < m) ++s;
  while (static_cast<__int128>(s - 1) * (s - 1) >= m) --s;

  // x - offset = i*s - j (i >= 1, 1 <= j <= s) として探索する。
  // baby step: b*a^j を記録する。
  std::unordered_map<long long, long long> baby;
  long long v = b;
  for (long long j = 1; j <= s; ++j) {
    v = mul(v, a);
    baby.emplace(v, j);
    // 元の値に戻れば周期を全探索済み。残りの表や giant step は不要。
    if (v == b) {
      const auto it = baby.find(k);
      return it == baby.end() ? -1 : offset + j - it->second;
    }
  }

  // a^s mod m
  long long step = 1;
  for (long long e = s, base = a; e > 0; e >>= 1) {
    if (e & 1) step = mul(step, base);
    base = mul(base, base);
  }

  // giant step: k*a^(i*s) を順に調べる。
  // 各 i は長さ s の連続区間に対応するので、最初の一致が最小解。
  v = k;
  const long long count = (m - 1) / s + 1;
  for (long long i = 1; i <= count; ++i) {
    v = mul(v, step);
    const auto it = baby.find(v);
    if (it != baby.end()) {
      const auto x = static_cast<__int128>(i) * s - it->second;
      if (x < m) return offset + static_cast<long long>(x);
    }
  }
  return -1;
}
