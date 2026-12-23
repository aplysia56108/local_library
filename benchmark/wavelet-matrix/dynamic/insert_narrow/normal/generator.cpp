#include "../../generator_common.hpp"

signed main() {
  return dynamic_wavelet_bench::generate<false, dynamic_wavelet_bench::Op::insert>();
}
