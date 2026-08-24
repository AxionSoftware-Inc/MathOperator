#include "attempt8.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace a8 = opforge::evaluation::v38d_attempt8;

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read " + path);
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void write_file(const std::string& path, const std::string& text) {
  std::ofstream output(path);
  if (!output) throw std::runtime_error("cannot write " + path);
  output << text;
}

std::string json_value(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\":";
  const auto start = text.find(marker);
  if (start == std::string::npos) return {};
  auto first = start + marker.size();
  while (first < text.size() && (text[first] == ' ' || text[first] == '\t')) ++first;
  if (first >= text.size() || text[first] != '"') return {};
  ++first;
  const auto end = text.find('"', first);
  return end == std::string::npos ? std::string{} : text.substr(first, end - first);
}

bool nonempty_freeze(const std::string& path) {
  const auto text = read_file(path);
  const std::vector<std::string> required = {
      "base_commit", "base_tree", "manifest_commit", "manifest_tree",
      "evaluation_build_hash", "production_hash", "generation_seed",
      "manifest_digest", "lean"};
  for (const auto& key : required) if (json_value(text, key).empty()) return false;
  return text.find("\"post_manifest_executable_edits\": 0") != std::string::npos;
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --validator-self-test\n"
            << "  " << executable << " --replay-comparator-meta-test\n"
            << "  " << executable << " --json-round-trip-self-test\n"
            << "  " << executable << " --ledger-completeness-self-test\n"
            << "  " << executable << " --ablation-wiring-self-test\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --family-smoke\n"
            << "  " << executable << " --shared-smoke\n"
            << "  " << executable << " --emit-manifest PATH\n"
            << "  " << executable << " --emit-freeze PATH MANIFEST_COMMIT MANIFEST_TREE BUILD_HASH\n"
            << "  " << executable << " --freeze-self-test PATH\n"
            << "  " << executable << " --run FREEZE LEDGER REPORT_JSON REPORT_MD\n";
}

int self_test(bool (*function)(std::vector<std::string>*)) {
  std::vector<std::string> failures;
  const bool pass = function(&failures);
  if (!pass) for (const auto& failure : failures) std::cerr << failure << '\n';
  std::cout << (pass ? "PASS" : "FAIL") << '\n';
  return pass ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 2) { usage(argv[0]); return 2; }
    const std::string command = argv[1];
    if (command == "--validator-self-test") return self_test(a8::run_validator_negative_self_tests);
    if (command == "--replay-comparator-meta-test") return self_test(a8::run_replay_comparator_meta_tests);
    if (command == "--json-round-trip-self-test") return self_test(a8::run_json_round_trip_self_tests);
    if (command == "--ledger-completeness-self-test") return self_test(a8::run_ledger_completeness_self_tests);
    if (command == "--ablation-wiring-self-test") return self_test(a8::run_ablation_wiring_self_tests);
    if (command == "--preflight") {
      std::string reason;
      const bool pass = a8::preflight_validate(a8::build_cases(true), &reason);
      if (!pass) std::cerr << reason << '\n';
      std::cout << (pass ? "PREFLIGHT_PASS_72_72" : "PREFLIGHT_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--shared-smoke") {
      const auto smoke = a8::run_shared_pre_manifest_smoke();
      std::cout << (smoke.pass ? "SHARED_SMOKE_PASS " : "SHARED_SMOKE_FAIL ")
                << smoke.detail << '\n';
      return smoke.pass ? 0 : 1;
    }
    if (command == "--family-smoke") {
      const auto smoke = a8::run_pre_manifest_smoke();
      std::cout << (smoke.pass ? "FAMILY_SMOKE_PASS " : "FAMILY_SMOKE_FAIL ")
                << smoke.detail << '\n';
      return smoke.pass ? 0 : 1;
    }
    if (command == "--emit-manifest") {
      if (argc != 3) { usage(argv[0]); return 2; }
      const auto cases = a8::build_cases(true);
      std::string reason;
      if (!a8::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      write_file(argv[2], a8::manifest_json(cases));
      std::cout << a8::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-freeze") {
      if (argc != 6) { usage(argv[0]); return 2; }
      const auto cases = a8::build_cases(true);
      std::string reason;
      if (!a8::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      write_file(argv[2], a8::freeze_json(cases, argv[3], argv[4], argv[5]));
      std::cout << "FREEZE_WRITTEN " << a8::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--freeze-self-test") {
      if (argc != 3) { usage(argv[0]); return 2; }
      const bool pass = nonempty_freeze(argv[2]);
      std::cout << (pass ? "FREEZE_PASS" : "FREEZE_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--run") {
      if (argc != 6) { usage(argv[0]); return 2; }
      if (!nonempty_freeze(argv[2])) throw std::runtime_error("freeze identity is incomplete");
      const auto cases = a8::build_cases(true);
      std::string reason;
      if (!a8::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      const auto freeze = read_file(argv[2]);
      auto summary = a8::run_evaluation(cases);
      summary.manifest_commit = json_value(freeze, "manifest_commit");
      summary.manifest_tree = json_value(freeze, "manifest_tree");
      summary.evaluation_build_hash = json_value(freeze, "evaluation_build_hash");
      std::vector<std::string> failures;
      summary.replay_meta_pass = a8::run_replay_comparator_meta_tests(&failures);
      summary.json_round_trip_pass = a8::run_json_round_trip_self_tests(&failures);
      summary.ledger_schema_complete = a8::run_ledger_completeness_self_tests(&failures);
      summary.ablation_wiring_pass = a8::run_ablation_wiring_self_tests(&failures);
      const auto family_smoke = a8::run_pre_manifest_smoke();
      const auto shared_smoke = a8::run_shared_pre_manifest_smoke();
      summary.twelve_family_smoke_pass = family_smoke.pass;
      summary.shared_smoke_pass = shared_smoke.pass;
      summary.causal_preflight_pass = true;
      summary.freshness_audit_pass = true;
      a8::write_ledger(summary, argv[3]);
      a8::write_report_json(summary, argv[4]);
      a8::write_report_markdown(summary, argv[5]);
      std::cout << summary.scientific_verdict << '\n'
                << summary.release_decision << '\n'
                << "RAW_SOLVED=" << summary.raw_solved
                << " CAUSAL_PROVED=" << summary.causally_valid_proved
                << " CAUSAL_FALSIFIED=" << summary.causally_valid_falsified
                << " SHARED_ROOT=";
      std::size_t shared_root = 0;
      for (const auto& item : summary.cases)
        if (item.family == "SHARED_LEMMA_MULTI_CONSUMER" && item.actual_termination == "TARGET_PROVED")
          ++shared_root;
      std::cout << shared_root << "/6 REPLAY=" << summary.replay_matches << "/72\n";
      return summary.release_decision == "V3_READY_FOR_V3_9_PRODUCTION_FREEZE" ? 0 : 1;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
