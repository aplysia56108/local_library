#include "../../generator_common.hpp"

signed main() {
  return bit_vector_bench::generate<bit_vector_bench::Op::insert, 50>();
}
