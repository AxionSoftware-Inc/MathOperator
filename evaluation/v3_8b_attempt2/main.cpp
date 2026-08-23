#include "evaluator.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace opforge::evaluation::v38b_attempt2;

namespace {

void write_text(const std::string& path, const std::string& content) {
  std::ofstream output(path);
  if (!output) throw std::runtime_error("cannot write " + path);
  output << content;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc >= 2 && std::string(argv[1]) == "--preflight") {
      std::string reason;
      if (!preflight_validate(&reason)) {
        std::cerr << "V3.8B_ATTEMPT2_PREFLIGHT=FAIL " << reason << '\n';
        return 2;
      }
      std::cout << "V3.8B_ATTEMPT2_PREFLIGHT=PASS cases=72 families=12 manifest_digest="
                << manifest_digest() << '\n';
      return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "--emit-manifest") {
      write_text(argv[2], manifest_json());
      std::cout << "V3.8B_ATTEMPT2_MANIFEST_WRITTEN path=" << argv[2]
                << " digest=" << manifest_digest() << " cases=72\n";
      return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "--freeze") {
      const auto production_hash = argc >= 4 ? argv[3] : std::string{};
      const auto evaluation_hash = argc >= 5 ? argv[4] : std::string{};
      write_text(argv[2], freeze_identity_json(production_hash, evaluation_hash));
      std::cout << "V3.8B_ATTEMPT2_FREEZE_WRITTEN path=" << argv[2]
                << " manifest_digest=" << manifest_digest() << '\n';
      return 0;
    }
    if (argc == 6 && std::string(argv[1]) == "--run") {
      const auto summary = run_evaluation(argv[2]);
      write_case_ledger(summary, argv[3]);
      write_report_json(summary, argv[4]);
      write_report_markdown(summary, argv[5]);
      std::size_t proved = 0;
      std::size_t falsified = 0;
      for (const auto& item : summary.cases) {
        proved += item.actual_termination == "TARGET_PROVED";
        falsified += item.actual_termination == "TARGET_FALSIFIED";
      }
      std::cout << "V3.8B ATTEMPT #2 FRESH POST-REMEDIATION EVALUATION\n"
                << "manifest_digest=" << summary.manifest_digest << '\n'
                << "fresh_cases=" << summary.cases.size() << '\n'
                << "proved=" << proved << " falsified=" << falsified << '\n'
                << "replay_matches=" << summary.replay_matches
                << " replay_mismatches=" << summary.replay_mismatches << '\n'
                << "checkpoint_matches=" << summary.checkpoint_matches
                << " checkpoint_tamper_rejections=" << summary.checkpoint_tamper_rejections << '\n'
                << "false_trusted_promotions=" << summary.false_trusted_promotions << '\n'
                << "false_falsifications=" << summary.false_falsifications << '\n'
                << "negative_control_violations=" << summary.negative_control_violations << '\n'
                << "scientific_verdict=V3_8B_FRESH_POST_REMEDIATION_EVALUATION_COMPLETED\n"
                << "release_decision=V3_9_BLOCKED_GENERALIZATION_WEAK\n";
      return 0;
    }
    std::cerr << "usage: --preflight | --emit-manifest path | --freeze path production_hash evaluation_hash | --run manifest ledger report-json report-md\n";
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "V3.8B_ATTEMPT2_ERROR=" << error.what() << '\n';
    return 1;
  }
}
