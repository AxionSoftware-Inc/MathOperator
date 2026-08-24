#include "attempt5.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string read_text(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read " + path);
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void print_smoke(const opforge::evaluation::v38d_attempt5::SmokeResult& smoke) {
  std::cout << (smoke.pass ? "PRE_MANIFEST_SMOKE_PASS" : "PRE_MANIFEST_PRODUCTION_CONTRACT_BLOCKER")
            << " SCENARIOS=" << smoke.scenarios << " ASSERTIONS=" << smoke.assertions
            << " DETAIL=" << smoke.detail << '\n';
  for (const auto& row : smoke.ablations)
    std::cout << "ABLATION " << row.name << " " << (row.necessity_pass ? "PASS" : "FAIL")
              << " CASES=" << row.cases << " PROVED=" << row.target_proved
              << " BLOCKED=" << row.blocked_or_unresolved << '\n';
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --validator-self-test\n"
            << "  " << executable << " --smoke\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --emit-manifest PATH\n"
            << "  " << executable << " --emit-freeze PATH [MANIFEST_COMMIT MANIFEST_TREE BUILD_HASH]\n"
            << "  " << executable << " --run MANIFEST LEDGER REPORT_JSON REPORT_MD\n";
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 2) {
      usage(argv[0]);
      return 2;
    }
    const std::string command = argv[1];
    if (command == "--validator-self-test") {
      std::vector<std::string> failures;
      const bool pass = opforge::evaluation::v38d_attempt5::run_validator_negative_self_tests(&failures);
      std::cout << (pass ? "VALIDATOR_NEGATIVE_SELF_TEST_PASS" : "VALIDATOR_NEGATIVE_SELF_TEST_FAIL")
                << " CASES=9\n";
      for (const auto& failure : failures) std::cout << "FAIL " << failure << '\n';
      return pass ? 0 : 3;
    }
    if (command == "--smoke") {
      const auto smoke = opforge::evaluation::v38d_attempt5::run_pre_manifest_smoke();
      print_smoke(smoke);
      return smoke.pass ? 0 : 3;
    }
    const auto cases = opforge::evaluation::v38d_attempt5::build_cases(true);
    std::string reason;
    if (!opforge::evaluation::v38d_attempt5::preflight_validate(cases, &reason)) {
      std::cerr << "PRE_MANIFEST_PRODUCTION_CONTRACT_BLOCKER " << reason << '\n';
      return 4;
    }
    if (command == "--preflight") {
      std::vector<std::string> failures;
      if (!opforge::evaluation::v38d_attempt5::run_validator_negative_self_tests(&failures)) {
        std::cerr << "VALIDATOR_NEGATIVE_SELF_TEST_FAIL\n";
        for (const auto& failure : failures) std::cerr << failure << '\n';
        return 6;
      }
      std::cout << "PREFLIGHT_PASS CASES=" << cases.size()
                << " MANIFEST_DIGEST="
                << opforge::evaluation::v38d_attempt5::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-manifest" && argc == 3) {
      std::ofstream output(argv[2]);
      if (!output) throw std::runtime_error("cannot write manifest");
      output << opforge::evaluation::v38d_attempt5::manifest_json(cases);
      std::cout << "MANIFEST_WRITTEN " << argv[2] << " DIGEST="
                << opforge::evaluation::v38d_attempt5::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-freeze" && (argc == 3 || argc == 6)) {
      const std::string manifest_commit = argc == 6 ? argv[3] : std::string{};
      const std::string manifest_tree = argc == 6 ? argv[4] : std::string{};
      const std::string build_hash = argc == 6 ? argv[5] : std::string{};
      std::ofstream output(argv[2]);
      if (!output) throw std::runtime_error("cannot write freeze");
      output << opforge::evaluation::v38d_attempt5::freeze_json(
          cases, manifest_commit, manifest_tree, build_hash);
      std::cout << "FREEZE_WRITTEN " << argv[2] << '\n';
      return 0;
    }
    if (command == "--run" && argc == 6) {
      if (read_text(argv[2]) != opforge::evaluation::v38d_attempt5::manifest_json(cases)) {
        std::cerr << "MANIFEST_MISMATCH\n";
        return 5;
      }
      const auto summary = opforge::evaluation::v38d_attempt5::run_evaluation(cases);
      opforge::evaluation::v38d_attempt5::write_ledger(summary, argv[3]);
      opforge::evaluation::v38d_attempt5::write_report_json(summary, argv[4]);
      opforge::evaluation::v38d_attempt5::write_report_markdown(summary, argv[5]);
      std::cout << summary.scientific_verdict << " RELEASE=" << summary.release_decision
                << " RAW_SOLVED=" << summary.raw_solved
                << " CAUSAL_VALID=" << summary.causally_valid_proved
                << " REPLAY=" << summary.replay_matches << "/" << cases.size()
                << " MANIFEST_DIGEST=" << summary.manifest_digest << '\n';
      return 0;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ATTEMPT5_ERROR " << error.what() << '\n';
    return 10;
  }
}
