#include "evaluator.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
  try {
    const std::string mode = argc > 1 ? argv[1] : "--emit-manifest";
    if (mode == "--emit-manifest") {
      const std::string path = argc > 2 ? argv[2] : "evaluation/v3_8_manifest.json";
      std::ofstream output(path);
      output << opforge::evaluation::v38::manifest_json();
      std::cout << "manifest_digest=" << opforge::evaluation::v38::manifest_digest() << "\n"
                << "fresh_cases=48\n";
      return 0;
    }
    if (mode == "--print-freeze") {
      const std::string path = argc > 2 ? argv[2] : "evaluation/v3_8_freeze.json";
      std::ofstream output(path);
      output << opforge::evaluation::v38::freeze_identity_json();
      std::cout << "freeze_written=" << path << "\n";
      return 0;
    }
    if (mode != "--run") throw std::runtime_error("usage: --emit-manifest [path] | --run manifest ledger report-json report-md");
    if (argc < 6) throw std::runtime_error("--run requires manifest, ledger, report-json, report-md");
    const auto summary = opforge::evaluation::v38::run_evaluation(argv[2]);
    opforge::evaluation::v38::write_case_ledger(summary, argv[3]);
    opforge::evaluation::v38::write_report_json(summary, argv[4]);
    opforge::evaluation::v38::write_report_markdown(summary, argv[5]);
    std::cout << "V3.8 FRESH UNTOUCHED RESEARCH EVALUATION\n"
              << "manifest_digest=" << summary.manifest_digest << "\n"
              << "fresh_cases=" << summary.cases.size() << "\n"
              << "replay_matches=" << summary.deterministic_replay_matches << "\n"
              << "replay_mismatches=" << summary.deterministic_replay_mismatches << "\n"
              << "checkpoint_matches=" << summary.checkpoint_matches << "\n"
              << "checkpoint_tamper_rejections=" << summary.checkpoint_tamper_rejections << "\n"
              << "false_trusted_promotions=" << summary.false_trusted_promotions << "\n"
              << "false_falsifications=" << summary.false_falsifications << "\n"
              << "negative_control_violations=" << summary.negative_control_violations << "\n"
              << "verdict=V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "V3.8 harness error: " << error.what() << '\n';
    return 2;
  }
}
