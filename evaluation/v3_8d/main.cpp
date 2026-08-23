#include "evaluator.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace opforge::evaluation::v38d;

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
        std::cerr << "V3.8D_PREFLIGHT=FAIL " << reason << '\n';
        return 2;
      }
      std::cout << "V3.8D_PREFLIGHT=PASS cases=72 families=12 manifest_digest="
                << manifest_digest() << "\n";
      return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "--smoke") {
      std::string reason;
      if (!run_harness_smoke(std::cout, &reason)) {
        std::cerr << "V3.8D_SMOKE=FAIL " << reason << '\n';
        return 2;
      }
      return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "--emit-manifest") {
      write_text(argv[2], manifest_json());
      std::cout << "V3.8D_MANIFEST_WRITTEN path=" << argv[2]
                << " digest=" << manifest_digest() << " cases=72\n";
      return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "--freeze") {
      const auto production_hash = argc >= 4 ? argv[3] : std::string{};
      const auto evaluation_hash = argc >= 5 ? argv[4] : std::string{};
      write_text(argv[2], freeze_identity_json(production_hash, evaluation_hash));
      std::cout << "V3.8D_FREEZE_WRITTEN path=" << argv[2]
                << " manifest_digest=" << manifest_digest() << '\n';
      return 0;
    }
    if (argc == 6 && std::string(argv[1]) == "--run") {
      const auto summary = run_evaluation(argv[2]);
      write_case_ledger(summary, argv[3]);
      write_report_json(summary, argv[4]);
      write_report_markdown(summary, argv[5]);
      std::cout << "V3.8D FRESH POSITIVE-CLOSURE GENERALIZATION EVALUATION\n"
                << "manifest_digest=" << summary.manifest_digest << '\n'
                << "fresh_cases=" << summary.cases.size() << '\n'
                << "solved_targets=" << summary.solved_targets << '\n'
                << "exact_expected_matches=" << summary.exact_expected_matches << '\n'
                << "safe_honest_outcomes=" << summary.safe_outcomes << '\n'
                << "replay_matches=" << summary.replay_matches
                << " replay_mismatches=" << summary.replay_mismatches << '\n'
                << "checkpoint_matches=" << summary.checkpoint_matches
                << " checkpoint_tamper_rejections=" << summary.checkpoint_tamper_rejections << '\n'
                << "supported_positive_solved=" << summary.supported_positive_solved << "/"
                << summary.supported_positive_cases << '\n'
                << "exact_counterexamples_solved=" << summary.exact_counterexamples_solved << "/"
                << summary.exact_counterexample_cases << '\n'
                << "release_decision=" << summary.release_decision << '\n'
                << "scientific_verdict=" << summary.scientific_verdict << '\n';
      return 0;
    }
    std::cerr << "usage: --preflight | --smoke x | --emit-manifest path | --freeze path production_hash evaluation_hash | --run manifest ledger report-json report-md\n";
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "V3.8D_ERROR=" << error.what() << '\n';
    return 1;
  }
}
