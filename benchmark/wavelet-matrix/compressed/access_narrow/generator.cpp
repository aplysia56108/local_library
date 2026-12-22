#include "../../generator_common.hpp"

int main() {
  return wavelet_bench::generate<wavelet_bench::Operation::access, false>();
}
