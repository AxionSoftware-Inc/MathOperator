#include "attempt9.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace a9 = opforge::evaluation::v38d_attempt9;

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
  const auto marker = "\"" + key + "\"";
  auto cursor = text.find(marker);
  while (cursor != std::string::npos) {
    auto first = cursor + marker.size();
    while (first < text.size() && (text[first] == ' ' || text[first] == '\t' ||
                                   text[first] == '\n' || text[first] == '\r')) ++first;
    if (first < text.size() && text[first] == ':') {
      ++first;
      while (first < text.size() && (text[first] == ' ' || text[first] == '\t' ||
                                     text[first] == '\n' || text[first] == '\r')) ++first;
      if (first >= text.size() || text[first] != '"') return {};
      ++first;
      std::string value;
      for (auto index = first; index < text.size(); ++index) {
        if (text[index] == '\\' && index + 1 < text.size()) {
          value.push_back(text[++index]);
        } else if (text[index] == '"') {
          return value;
        } else {
          value.push_back(text[index]);
        }
      }
      return {};
    }
    cursor = text.find(marker, cursor + marker.size());
  }
  return {};
}

bool nonempty_freeze(const std::string& path) {
  const auto text = read_file(path);
  const std::vector<std::string> required = {
      "base_commit", "base_tree", "base_parent", "manifest_commit", "manifest_tree",
      "evaluation_build_hash", "production_hash", "generation_seed", "manifest_digest", "lean"};
  for (const auto& key : required) if (json_value(text, key).empty()) return false;
  return text.find("\"base_commit\": \"e4856eecc05686004c2dfa7395bc032300a40ac2\"") != std::string::npos &&
      text.find("\"base_tree\": \"0fb80e0984c24ac51b693b2fa3966d4264062afd\"") != std::string::npos &&
      text.find("\"post_manifest_executable_edits\": 0") != std::string::npos;
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --shared-aggregation-self-test\n"
            << "  " << executable << " --causal-extractor-self-test\n"
            << "  " << executable << " --json-round-trip-self-test\n"
            << "  " << executable << " --report-dry-run-self-test\n"
            << "  " << executable << " --ledger-completeness-self-test\n"
            << "  " << executable << " --ablation-wiring-self-test\n"
            << "  " << executable << " --replay-comparator-meta-test\n"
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
    if (command == "--shared-aggregation-self-test") return self_test(a9::run_shared_aggregation_self_tests);
    if (command == "--causal-extractor-self-test") return self_test(a9::run_causal_extractor_self_tests);
    if (command == "--json-round-trip-self-test") return self_test(a9::run_json_round_trip_self_tests);
    if (command == "--report-dry-run-self-test") return self_test(a9::run_report_dry_run_self_tests);
    if (command == "--ledger-completeness-self-test") return self_test(a9::run_ledger_completeness_self_tests);
    if (command == "--ablation-wiring-self-test") return self_test(a9::run_ablation_wiring_self_tests);
    if (command == "--replay-comparator-meta-test") return self_test(a9::run_replay_comparator_meta_tests);
    if (command == "--preflight") {
      std::string reason;
      const bool pass = a9::preflight_validate(a9::build_cases(true), &reason);
      if (!pass) std::cerr << reason << '\n';
      std::cout << (pass ? "PREFLIGHT_PASS_72_72" : "PREFLIGHT_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--family-smoke") {
      const auto smoke = a9::run_family_smoke();
      std::cout << (smoke.pass ? "FAMILY_SMOKE_PASS " : "FAMILY_SMOKE_FAIL ") << smoke.detail << '\n';
      return smoke.pass ? 0 : 1;
    }
    if (command == "--shared-smoke") {
      const auto smoke = a9::run_three_shared_smoke();
      std::cout << (smoke.pass ? "SHARED_SMOKE_PASS " : "SHARED_SMOKE_FAIL ") << smoke.detail << '\n';
      return smoke.pass ? 0 : 1;
    }
    if (command == "--emit-manifest") {
      if (argc != 3) { usage(argv[0]); return 2; }
      const auto cases = a9::build_cases(true);
      std::string reason;
      if (!a9::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      write_file(argv[2], a9::manifest_json(cases));
      std::cout << a9::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-freeze") {
      if (argc != 6) { usage(argv[0]); return 2; }
      const auto cases = a9::build_cases(true);
      std::string reason;
      if (!a9::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      write_file(argv[2], a9::freeze_json(cases, argv[3], argv[4], argv[5]));
      std::cout << "FREEZE_WRITTEN " << a9::manifest_digest(cases) << '\n';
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
      const auto cases = a9::build_cases(true);
      std::string reason;
      if (!a9::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      const auto freeze = read_file(argv[2]);
      auto summary = a9::run_evaluation(cases);
      summary.manifest_commit = json_value(freeze, "manifest_commit");
      summary.manifest_tree = json_value(freeze, "manifest_tree");
      summary.evaluation_build_hash = json_value(freeze, "evaluation_build_hash");
      std::vector<std::string> failures;
      summary.shared_aggregation_meta = a9::run_shared_aggregation_self_tests(&failures);
      summary.causal_extractor_meta = a9::run_causal_extractor_self_tests(&failures);
      summary.json_round_trip = a9::run_json_round_trip_self_tests(&failures);
      summary.report_dry_run = a9::run_report_dry_run_self_tests(&failures);
      summary.ledger_complete = a9::run_ledger_completeness_self_tests(&failures);
      summary.ablation_wiring = a9::run_ablation_wiring_self_tests(&failures);
      const auto family_smoke = a9::run_family_smoke();
      const auto shared_smoke = a9::run_three_shared_smoke();
      summary.family_smoke = family_smoke.pass;
      summary.real_shared_smoke = shared_smoke.pass;
      summary.shared_checkpoint_smoke = shared_smoke.pass;
      summary.preflight = a9::preflight_validate(cases, &reason);
      summary.causal_extractor_meta = summary.causal_extractor_meta && failures.empty();
      if (!summary.shared_aggregation_meta || !summary.causal_extractor_meta ||
          !summary.json_round_trip || !summary.report_dry_run || !summary.ledger_complete ||
          !summary.ablation_wiring || !summary.family_smoke || !summary.real_shared_smoke ||
          !summary.preflight) {
        summary.release_decision = "V3_9_BLOCKED_EVALUATOR_CLOSURE";
      }
      a9::write_ledger(summary, argv[3]);
      a9::write_report_json(summary, argv[4]);
      a9::write_report_markdown(summary, argv[5]);
      for (const auto& failure : failures) std::cerr << failure << '\n';
      std::cout << summary.scientific_verdict << '\n'
                << summary.release_decision << '\n'
                << "RAW_SOLVED=" << summary.raw_solved
                << " CAUSAL_PROVED=" << summary.causal_proved
                << " CAUSAL_FALSIFIED=" << summary.causal_falsified
                << " SHARED=" << summary.shared_activation << "/6"
                << " ORDER=" << summary.shared_causal_order << "/6"
                << " CHECKPOINT=" << summary.shared_semantic_checkpoint << "/6"
                << " REPLAY=" << summary.replay_matches << "/72\n";
      return summary.release_decision == "V3_READY_FOR_V3_9_PRODUCTION_FREEZE" ? 0 : 1;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
