#include "../../generator_common.hpp"

signed main() {
  return bit_vector_bench::generate<bit_vector_bench::Op::rank_pair, 50>();
}
