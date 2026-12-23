#include "../../btree_adapter.hpp"
#include "../../benchmark_common.hpp"

signed main() {
  return bit_vector_bench::benchmark<bit_vector_bench::BtreeBits, bit_vector_bench::Op::access_rank>();
}
