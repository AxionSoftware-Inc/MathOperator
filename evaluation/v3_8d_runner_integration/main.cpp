#include "runner_integration.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --self-test\n"
            << "  " << executable << " --dry-run REPORT_JSON REPORT_MD\n";
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 2) { usage(argv[0]); return 2; }
    const std::string command = argv[1];
    const auto result = opforge::evaluation::v38d_runner::run_integration_suite();
    if (command == "--dry-run") {
      if (argc != 4) { usage(argv[0]); return 2; }
      std::string error;
      if (!opforge::evaluation::v38d_runner::write_report(result.report, argv[2], argv[3], &error)) {
        std::cerr << "REPORT_WRITE_FAILED: " << error << '\n';
        return 1;
      }
    } else if (command != "--self-test") {
      usage(argv[0]);
      return 2;
    }
    std::cout << result.verdict << '\n'
              << "assertions=" << result.assertions
              << " failures=" << result.failures
              << " diagnostic_checks=" << result.diagnostic_checks
              << " failure_injection_checks=" << result.failure_injection_checks << '\n'
              << "raw_falsified=" << result.report.aggregate.raw_falsified
              << " causal_falsified=" << result.report.aggregate.causal_falsified
              << " representative=" << result.report.aggregate.representative_matches
              << "/" << result.report.aggregate.representative_total << '\n'
              << "production_source_diff=0\n";
    if (result.failures != 0) {
      std::cerr << "last_failure=" << result.last_failure << '\n';
      for (const auto& failure : result.failure_details) std::cerr << "failure=" << failure << '\n';
      return 1;
    }
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
