#include "../../../benchmark_common.hpp"

signed main() {
  return integer_set_bench::benchmark<IntegerMultiSet<>, integer_set_bench::Op::lower_bound>();
}
