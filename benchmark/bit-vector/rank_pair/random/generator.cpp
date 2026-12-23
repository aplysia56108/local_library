#include "../../generator_common.hpp"

signed main() {
  using namespace bit_vector_bench;
  return generate<Op::rank_pair, 50, RankPairRange::random>();
}
