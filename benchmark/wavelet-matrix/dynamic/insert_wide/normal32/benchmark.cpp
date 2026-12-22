#include "../../benchmark_common.hpp"

signed main() {
  return dynamic_wavelet_bench::benchmark<false, true, dynamic_wavelet_bench::Op::insert, true>();
}
