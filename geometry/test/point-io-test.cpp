#include <cassert>
#include <iostream>
#include <sstream>
#include <vector>

#include "utility/io.hpp"
#include "geometry/point.hpp"

signed main() {
  std::istringstream is("-2 3 4 -5 6 7");
  Point<> p;
  std::vector<Point<>> v(2);
  is >> p >> v;
  assert((p == Point<>{-2, 3}));
  assert((v == std::vector<Point<>>{{4, -5}, {6, 7}}));
  std::ostringstream os;
  os << p;
  assert(os.str() == "-2 3");
  std::ostringstream vs;
  vs << v;
  assert(vs.str() == "4 -5 6 7");
  std::cerr << "point IO tests all passed!\n";
}
