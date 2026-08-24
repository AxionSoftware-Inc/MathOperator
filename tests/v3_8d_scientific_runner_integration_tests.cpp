#include "../evaluation/v3_8d_runner_integration/runner_integration.hpp"

#include <cassert>

int main() {
  const auto result = opforge::evaluation::v38d_runner::run_integration_suite();
  assert(result.failures == 0);
  assert(result.verdict == "V3_8D_SCIENTIFIC_RUNNER_INTEGRATION_CLOSURE_DEMONSTRATED");
  assert(result.report.aggregate.raw_falsified == 6);
  assert(result.report.aggregate.causal_falsified == 6);
  assert(result.report.aggregate.representative_matches == 24);
  assert(result.report.aggregate.representative_total == 24);
  assert(result.production_unchanged);
  return 0;
}
