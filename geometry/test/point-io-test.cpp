#include <cassert>
#include <iostream>
#include <sstream>
#include <vector>

#include "utility/io.hpp"
#include "geometry/point.hpp"
#include "geometry/segment.hpp"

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
  std::istringstream ls("1 2 3 4 5 6 7 8");
  Line<> l;
  Segment<> s;
  ls >> l >> s;
  assert((l.a == Point<>{1, 2} && l.b == Point<>{3, 4}));
  assert((s.a == Point<>{5, 6} && s.b == Point<>{7, 8}));
  std::ostringstream los, sos;
  los << l;
  sos << s;
  assert(los.str() == "1 2 3 4");
  assert(sos.str() == "5 6 7 8");
  std::cerr << "point and line/segment IO tests all passed!\n";
}
