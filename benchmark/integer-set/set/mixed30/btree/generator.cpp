#include "../../../generator_common.hpp"

signed main() {
  return integer_set_bench::generate<false, 30, integer_set_bench::Op::mixed>();
}
