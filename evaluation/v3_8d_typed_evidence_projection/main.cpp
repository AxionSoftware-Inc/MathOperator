#include "evidence_projection.hpp"

#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
  const auto result = opforge::evaluation::v38d_evidence::run_diagnostic_suite();
  if (argc == 4) {
    std::ofstream json(argv[1]);
    std::ofstream markdown(argv[2]);
    std::ofstream ledger(argv[3]);
    json << opforge::evaluation::v38d_evidence::report_json(result);
    markdown << opforge::evaluation::v38d_evidence::report_markdown(result);
    ledger << opforge::evaluation::v38d_evidence::ledger_json(result);
  }
  std::cout << result.verdict << '\n'
            << "assertions=" << result.assertions
            << " failures=" << result.failures
            << " failure_injections=" << result.failure_injections << '\n';
  for (const auto& note : result.notes) std::cout << "failure: " << note << '\n';
  return result.failures == 0 ? 0 : 1;
}
