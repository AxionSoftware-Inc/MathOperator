#include "attempt7.hpp"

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
std::string field(const std::string& document, const std::string& key) {
  const auto key_begin = document.find("\"" + key + "\"");
  if (key_begin == std::string::npos) return {};
  auto value_begin = document.find(':', key_begin + key.size() + 2);
  if (value_begin == std::string::npos) return {};
  ++value_begin;
  while (value_begin < document.size() &&
         (document[value_begin] == ' ' || document[value_begin] == '\t' ||
          document[value_begin] == '\n' || document[value_begin] == '\r')) ++value_begin;
  if (value_begin >= document.size() || document[value_begin] != '"') return {};
  const auto start = ++value_begin;
  const auto end = document.find('"', start);
  return end == std::string::npos ? std::string{} : document.substr(start, end - start);
}
void print_failures(const std::vector<std::string>& failures) { for (const auto& item : failures) std::cout << "FAIL " << item << '\n'; }
void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --validator-self-test\n"
            << "  " << executable << " --replay-comparator-meta-test\n"
            << "  " << executable << " --real-replay-smoke\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --emit-manifest PATH\n"
            << "  " << executable << " --emit-freeze PATH COMMIT TREE BUILD_HASH\n"
            << "  " << executable << " --freeze-self-test PATH\n"
            << "  " << executable << " --run MANIFEST FREEZE LEDGER REPORT_JSON REPORT_MD\n";
}
}

int main(int argc, char** argv) {
  namespace a7 = opforge::evaluation::v38d_attempt7;
  try {
    if (argc < 2) { usage(argv[0]); return 2; }
    const std::string command = argv[1];
    if (command == "--validator-self-test") {
      std::vector<std::string> failures; const bool pass = a7::run_validator_negative_self_tests(&failures);
      std::cout << (pass ? "VALIDATOR_NEGATIVE_SELF_TEST_PASS" : "VALIDATOR_NEGATIVE_SELF_TEST_FAIL") << " CASES=4\n";
      print_failures(failures); return pass ? 0 : 3;
    }
    if (command == "--replay-comparator-meta-test") {
      std::vector<std::string> failures; const bool pass = a7::run_replay_comparator_meta_tests(&failures);
      std::cout << (pass ? "REPLAY_COMPARATOR_META_TEST_PASS" : "REPLAY_COMPARATOR_META_TEST_FAIL") << " TESTS=11\n";
      print_failures(failures); return pass ? 0 : 3;
    }
    if (command == "--real-replay-smoke") {
      std::vector<std::string> failures; const bool pass = a7::run_real_replay_smoke(&failures);
      std::cout << (pass ? "REAL_REPLAY_SMOKE_PASS" : "REAL_REPLAY_SMOKE_FAIL") << " CASES=8\n";
      print_failures(failures); return pass ? 0 : 3;
    }
    const auto cases = a7::build_cases(true);
    std::string reason;
    if (!a7::preflight_validate(cases, &reason)) {
      std::cerr << "PRE_MANIFEST_BLOCKER " << reason << '\n'; return 4;
    }
    if (command == "--preflight") {
      std::vector<std::string> failures;
      const bool validator = a7::run_validator_negative_self_tests(&failures);
      const bool json = a7::run_json_round_trip_self_tests(&failures);
      const bool ablation = a7::run_ablation_wiring_self_tests(&failures);
      const bool meta = a7::run_replay_comparator_meta_tests(&failures);
      const bool real = a7::run_real_replay_smoke(&failures);
      if (!(validator && json && ablation && meta && real)) {
        std::cerr << "PRE_MANIFEST_SELF_TEST_BLOCKER\n"; print_failures(failures); return 6;
      }
      std::cout << "PREFLIGHT_PASS CASES=72 CAUSAL_PREFLIGHT=72/72 MANIFEST_DIGEST=" << a7::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-manifest" && argc == 3) {
      std::ofstream output(argv[2]); if (!output) throw std::runtime_error("cannot write manifest");
      output << a7::manifest_json(cases);
      std::cout << "MANIFEST_WRITTEN DIGEST=" << a7::manifest_digest(cases) << '\n'; return 0;
    }
    if (command == "--emit-freeze" && argc == 6) {
      std::ofstream output(argv[2]); if (!output) throw std::runtime_error("cannot write freeze");
      output << a7::freeze_json(cases, argv[3], argv[4], argv[5]);
      std::cout << "FREEZE_WRITTEN\n"; return 0;
    }
    if (command == "--freeze-self-test" && argc == 3) {
      std::vector<std::string> failures; const bool pass = a7::freeze_self_test(argv[2], &failures);
      std::cout << (pass ? "FREEZE_SELF_TEST_PASS" : "FREEZE_SELF_TEST_FAIL") << '\n';
      print_failures(failures); return pass ? 0 : 7;
    }
    if (command == "--run" && argc == 7) {
      if (read_text(argv[2]) != a7::manifest_json(cases)) { std::cerr << "MANIFEST_MISMATCH\n"; return 5; }
      std::vector<std::string> freeze_failures;
      if (!a7::freeze_self_test(argv[3], &freeze_failures)) {
        std::cerr << "FREEZE_SELF_TEST_BLOCKER\n"; print_failures(freeze_failures); return 7;
      }
      const auto freeze = read_text(argv[3]);
      auto summary = a7::run_evaluation(cases);
      summary.manifest_commit = field(freeze, "manifest_commit");
      summary.manifest_tree = field(freeze, "manifest_tree");
      summary.evaluation_build_hash = field(freeze, "evaluation_build_hash");
      a7::write_ledger(summary, argv[4]);
      a7::write_report_json(summary, argv[5]);
      a7::write_report_markdown(summary, argv[6]);
      std::cout << summary.scientific_verdict << " RELEASE=" << summary.release_decision
                << " RAW_SOLVED=" << summary.raw_solved << " SHARED_ROOT=" << summary.shared_root_target_proved
                << " REPLAY=" << summary.replay_matches << "/72 REPRESENTATIVE="
                << summary.representative_replay_matches << "/" << summary.representative_replay_total
                << " MANIFEST_DIGEST=" << summary.manifest_digest << '\n';
      return 0;
    }
    usage(argv[0]); return 2;
  } catch (const std::exception& error) {
    std::cerr << "ATTEMPT7_ERROR " << error.what() << '\n'; return 10;
  }
}
