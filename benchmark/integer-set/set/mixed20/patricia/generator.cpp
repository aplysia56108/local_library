#include "../../../generator_common.hpp"

signed main() {
  return integer_set_bench::generate<false, 20, integer_set_bench::Op::mixed>();
}
