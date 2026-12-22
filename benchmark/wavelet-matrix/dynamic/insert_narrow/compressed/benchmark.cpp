#include "../../benchmark_common.hpp"

signed main() {
  return dynamic_wavelet_bench::benchmark<true, false, dynamic_wavelet_bench::Op::insert>();
}
