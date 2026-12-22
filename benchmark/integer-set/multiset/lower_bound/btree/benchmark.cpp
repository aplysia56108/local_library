#include "data-structure/btree/bplustree-set.hpp"
#include "../../../benchmark_common.hpp"

signed main() {
  return integer_set_bench::benchmark<Bplustree_Set<long long, SetType::MultiSet, std::less<long long>, 8>, integer_set_bench::Op::lower_bound>();
}
