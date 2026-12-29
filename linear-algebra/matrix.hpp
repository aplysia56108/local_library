#pragma once

#include <cassert>
#include <utility>
#include <vector>

/** @brief 通常の数値型・modint 向けの行列演算。 */
template <class T>
struct MatrixArithmetic {
  static T zero() { return T{}; }
  static T one() { return T{1}; }
  static T add(const T& a, const T& b) { return a + b; }
  static T mul(const T& a, const T& b) { return a * b; }
};

/**
 * @brief 正方行列の積、累乗、列ベクトルへの作用。
 * @tparam Ops zero/one/add/mul を提供する半環。通常の算術が既定。
 *
 * @par ユースケース
 * DP が一定の線形遷移を持ち、非常に大きなステップ数 K の状態や経路数を求める。
 * Matrix の pow(K) を初期の列ベクトルへ apply する。通常の環以外の遷移は Ops の zero/one/add/mul を定義する。
 *
 * 実装例（Verify）: `linear-algebra/verify/abc009-d.cpp`。
 */
template <class T, class Ops = MatrixArithmetic<T>>
class Matrix {
  std::vector<std::vector<T>> a;

 public:
  explicit Matrix(long long n = 0) : a(n, std::vector<T>(n, Ops::zero())) {
    assert(n >= 0);
  }

  explicit Matrix(std::vector<std::vector<T>> a) : a(std::move(a)) {
    for ([[maybe_unused]] const auto& row : this->a)
      assert(row.size() == this->a.size());
  }

  long long size() const { return a.size(); }
  const std::vector<T>& operator[](long long i) const { return a[i]; }
  std::vector<T>& operator[](long long i) { return a[i]; }

  /** @brief N 次単位行列。計算量 O(N^2)。 */
  static Matrix identity(long long n) {
    Matrix res(n);
    for (long long i = 0; i < n; ++i) res[i][i] = Ops::one();
    return res;
  }

  /**
   * @brief 行列積（同じ次元が必要）。
   * ### 計算量
   * O(N^3) 時間・O(N^2) 空間
   */
  Matrix operator*(const Matrix& b) const {
    const long long n = size();
    assert(n == b.size());
    Matrix res(n);
    for (long long i = 0; i < n; ++i)
      for (long long k = 0; k < n; ++k)
        for (long long j = 0; j < n; ++j)
          res[i][j] = Ops::add(res[i][j], Ops::mul(a[i][k], b[k][j]));
    return res;
  }

  /**
   * @brief 非負整数 k 乗を求める。0 乗は単位行列。
   * ### 計算量
   * O(N^3 log(k+2)) 時間・O(N^2) 空間
   */
  Matrix pow(long long k) const {
    assert(k >= 0);
    Matrix res = identity(size()), base = *this;
    for (; k > 0; k >>= 1) {
      if (k & 1) res = res * base;
      if (k > 1) base = base * base;
    }
    return res;
  }

  /**
   * @brief 列ベクトル v への左からの作用 A v。
   * ### 計算量
   * O(N^2) 時間・O(N) 空間
   */
  std::vector<T> apply(const std::vector<T>& v) const {
    const long long n = size();
    assert(static_cast<long long>(v.size()) == n);
    std::vector<T> res(n, Ops::zero());
    for (long long i = 0; i < n; ++i)
      for (long long j = 0; j < n; ++j)
        res[i] = Ops::add(res[i], Ops::mul(a[i][j], v[j]));
    return res;
  }
};
