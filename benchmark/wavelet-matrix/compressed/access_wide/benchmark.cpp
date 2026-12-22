#include "data-structure/wavelet-matrix/compressed-wavelet-matrix.hpp"
#include "../../benchmark_common.hpp"

int main() {
  return wavelet_bench::benchmark<wavelet_bench::Operation::access,
                                  CompressedWaveletMatrix>();
}
