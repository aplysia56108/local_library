#include "../../benchmark_common.hpp"

signed main() {
  return bit_vector_bench::benchmark<DynamicBitVector32, bit_vector_bench::Op::rank_pair>();
}
