#include "hardening.hpp"

#include <iostream>

int main() {
  const auto result = opforge::evaluation::v38d_hardening::run_hardening_suite();
  std::cout << "V3.8D_EVALUATOR_HARDENING\n"
            << "assertions=" << result.assertions << " failures=" << result.failures << '\n'
            << "positive_causal_cases=" << result.positive_causal_cases << '\n'
            << "negative_mutations=" << result.negative_mutations << '\n'
            << "fresh_topologies=" << result.fresh_topologies << '\n'
            << "excluded_v3_8e_smoke_cases=" << result.v38e_smoke_cases << '\n'
            << "production_unchanged=" << (result.production_unchanged ? "true" : "false") << '\n'
            << "attempt9_invalid=" << (result.historical_attempt9_invalid ? "true" : "false") << '\n'
            << "verdict=" << result.verdict << '\n';
  for (const auto& note : result.notes) std::cout << "note=" << note << '\n';
  return result.failures == 0 ? 0 : 1;
}
