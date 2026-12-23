#include "../../move-benchmark.hpp"

signed main() {
  return bit_vector_move_bench::benchmark<DynamicBitVector<64>>();
}
