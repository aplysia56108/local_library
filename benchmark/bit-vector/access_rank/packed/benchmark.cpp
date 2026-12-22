#include "../../benchmark_common.hpp"

signed main() {
  return bit_vector_bench::benchmark<DynamicBitVector, bit_vector_bench::Op::access_rank>();
}
