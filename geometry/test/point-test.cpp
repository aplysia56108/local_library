#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <type_traits>
#include <utility>
#include <vector>

#include "geometry/point.hpp"

using P = Point<>;

void arithmetic_tests() {
  constexpr P a{3, 4}, b{-2, 5};
  static_assert(a + b == P{1, 9});
  static_assert(a - b == P{5, -1});
  static_assert(-a == P{-3, -4});
  static_assert(+a == a);
  static_assert(P{} == P{0, 0});
  static_assert(a * 2 == P{6, 8});
  static_assert(2 * a == P{6, 8});
  static_assert(a / 2 == P{1, 2});
  static_assert(P{-3, -5} / 2 == P{-1, -2});
  static_assert(std::same_as<decltype(a * 0.5L), Point<long double>>);
  static_assert(a * 0.5L == Point<long double>{1.5L, 2});
  static_assert(a / 2.0 == Point<double>{1.5, 2});
  static_assert(a.cast<double>() == Point<double>{3, 4});
  static_assert(a.val() == std::pair{3LL, 4LL});
  static_assert(std::is_aggregate_v<P> && std::is_trivially_copyable_v<P>);
  static_assert(std::same_as<P::value_type, long long>);

  P p = a;
  assert(&(p += b) == &p && p == (P{1, 9}));
  assert(&(p -= b) == &p && p == a);
  assert(&(p *= -2) == &p && p == (P{-6, -8}));
  assert(&(p /= 2U) == &p && p == (P{-3, -4}));

  std::vector<P> points{{2, 1}, {-1, 1}, {2, 0}, {2, 1}};
  std::sort(points.begin(), points.end());
  assert((points == std::vector<P>{{-1, 1}, {2, 0}, {2, 1}, {2, 1}}));
  std::istringstream input("-7 10 0.5 -1.25");
  Point<double> f;
  input >> p >> f;
  assert(p == (P{-7, 10}));
  assert(f == (Point<double>{0.5, -1.25}));
  std::cerr << "arithmetic tests all passed!\n";
}

void vector_tests() {
  constexpr P a{3, 4}, b{-2, 5};
  static_assert(std::same_as<decltype(dot(a, b)), __int128>);
  static_assert(dot(a, b) == 14);
  static_assert(cross(a, b) == 23);
  static_assert(cross(b, a) == -23);
  static_assert(cross(P{1, 1}, P{4, 5}, P{-1, 6}) == 23);
  static_assert(norm2(a) == 25);
  static_assert(distance2(a, b) == 26);
  static_assert(rotate90(a) == P{-4, 3});
  static_assert(rotate90(rotate90(a)) == -a);
  constexpr auto x = 1000000000000000000LL;
  static_assert(norm2(P{x, x}) == static_cast<__int128>(x) * x * 2);
  constexpr auto lo = std::numeric_limits<long long>::min();
  static_assert(cross(P{lo, 0}, P{0, 0}, P{lo, 1}) ==
                -static_cast<__int128>(lo));
  static_assert(distance2(P{lo, 0}, P{0, 0}) ==
                static_cast<__int128>(lo) * lo);
  assert(norm(a) == 5);
  assert(std::abs(distance(a, b) - std::sqrt(26.0L)) < 1e-15L);
  const auto r = rotate(a, std::acos(-1.0L) / 2);
  assert(std::abs(r.x + 4) < 1e-12L && std::abs(r.y - 3) < 1e-12L);
  constexpr Point<double> f{0.5, 2}, g{-1.5, 3};
  static_assert(std::same_as<decltype(dot(f, g)), long double>);
  static_assert(dot(f, g) == 5.25L);
  static_assert(cross(f, g) == 4.5L);
  std::cerr << "vector tests all passed!\n";
}

void orientation_tests() {
  constexpr P a{0, 0}, b{2, 2};
  static_assert(orientation(a, b, P{0, 1}) == 1);
  static_assert(orientation(a, b, P{1, 0}) == -1);
  static_assert(orientation(a, b, P{3, 3}) == 0);
  static_assert(orientation(a, a, b) == 0);
  static_assert(ccw(a, b, P{0, 1}) == 1);
  static_assert(ccw(a, b, P{1, 0}) == -1);
  static_assert(ccw(a, b, P{-1, -1}) == 2);
  static_assert(ccw(a, b, P{3, 3}) == -2);
  static_assert(ccw(a, b, P{1, 1}) == 0);
  static_assert(ccw(a, b, a) == 0 && ccw(a, b, b) == 0);
  static_assert(ccw(b, a, P{3, 3}) == 2);
  static_assert(ccw(b, a, P{-1, -1}) == -2);
  static_assert(ccw(a, a, a) == 0 && ccw(a, a, b) == -2);
  static_assert(ccw(P{0, 2}, P{0, -2}, P{0, 3}) == 2);
  static_assert(ccw(P{0, 2}, P{0, -2}, P{0, -3}) == -2);
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  constexpr P p{lo, lo}, q{hi, hi - 1}, r{hi - 1, hi - 2};
  static_assert(orientation(p, q, r) == -1);
  static_assert(orientation(p, r, q) == 1);
  static_assert(orientation(q, p, r) == 1);
  static_assert(orientation(p, q, P{lo, hi}) == 1);
  static_assert(orientation(p, q, P{hi, lo}) == -1);
  static_assert(orientation(p.val(), q.val(), r.val()) == -1);
  static_assert(ccw(P{lo, lo}, P{hi, hi}, P{0, 0}) == 0);
  static_assert(ccw(P{lo, hi}, P{0, hi}, P{hi, hi}) == -2);
  using U = Point<unsigned long long>;
  constexpr auto m = std::numeric_limits<unsigned long long>::max();
  static_assert(orientation(U{0, 0}, U{m, m - 1}, U{m - 1, m - 2}) == -1);
  static_assert(orientation(U{m, m}, U{0, m}, U{m, 0}) == 1);
  static_assert(ccw(U{m, m}, U{1, 1}, U{0, 0}) == -2);
  static_assert(orientation(Point<double>{0, 0}, Point<double>{1, 0},
                            Point<double>{0, 0.5}) == 1);

  std::mt19937_64 rng(12345);
  auto generate = [&]() {
    return P{static_cast<long long>(rng() % 2000001) - 1000000,
             static_cast<long long>(rng() % 2000001) - 1000000};
  };
  for (long long i = 0; i < 2000; ++i) {
    const auto x = generate(), y = generate(), z = generate();
    const auto d = cross(y - x, z - x);
    const long long expected = d > 0 ? 1 : d < 0 ? -1 : 0;
    assert(orientation(x, y, z) == expected);
    assert(orientation(x.val(), y.val(), z.val()) == expected);
  }
  std::cerr << "orientation tests all passed!\n";
}

signed main() {
  arithmetic_tests();
  vector_tests();
  orientation_tests();
  std::cerr << "point tests all passed!\n";
}
