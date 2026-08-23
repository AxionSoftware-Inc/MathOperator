#include "../evaluation/v3_8b_attempt2/evaluator.hpp"

#include <iostream>
#include <string>

int main() {
  std::string reason;
  if (!opforge::evaluation::v38b_attempt2::run_harness_smoke(std::cout, &reason)) {
    std::cerr << "HARNESS_SMOKE_ONLY=FAIL " << reason << '\n';
    return 1;
  }
  return 0;
}
