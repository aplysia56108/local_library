#include "../../../generator_common.hpp"

signed main() {
  return integer_set_bench::generate<true, 12, integer_set_bench::Op::lower_bound>();
}
