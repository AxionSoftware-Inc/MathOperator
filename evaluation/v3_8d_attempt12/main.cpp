#include "attempt12.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <cstdlib>

namespace {

namespace a12 = opforge::evaluation::v38d_attempt12;

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read " + path);
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void write_file(const std::string& path, const std::string& value) {
  std::ofstream output(path);
  if (!output) throw std::runtime_error("cannot write " + path);
  output << value;
}

std::string field(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\"";
  const auto begin = text.find(marker);
  if (begin == std::string::npos) return {};
  auto colon = text.find(':', begin + marker.size());
  if (colon == std::string::npos) return {};
  auto quote = text.find('"', colon + 1);
  if (quote == std::string::npos) return {};
  const auto end = text.find('"', quote + 1);
  return end == std::string::npos ? std::string{} : text.substr(quote + 1, end - quote - 1);
}

std::string environment_or(const char* name, const std::string& fallback) {
  const char* value = std::getenv(name);
  return value && *value ? value : fallback;
}

void usage(const char* exe) {
  std::cerr << "usage:\n"
            << "  " << exe << " --preflight\n"
            << "  " << exe << " --family-smoke\n"
            << "  " << exe << " --shared-smoke\n"
            << "  " << exe << " --emit-manifest PATH\n"
            << "  " << exe << " --emit-a1 PATH\n"
            << "  " << exe << " --emit-a2 PATH A1_COMMIT A1_TREE BINARY_SHA256\n"
            << "  " << exe << " --run A2_PATH LEDGER JSON MD\n";
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 2) { usage(argv[0]); return 2; }
    const std::string command = argv[1];
    const auto cases = a12::build_cases();
    if (command == "--preflight") {
      std::string reason;
      const bool pass = a12::structural_preflight(cases, &reason) &&
                        a12::freshness_audit(cases, &reason);
      if (!pass) std::cerr << reason << '\n';
      std::cout << (pass ? "PREFLIGHT_PASS_72_72" : "PREFLIGHT_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--family-smoke" || command == "--shared-smoke") {
      std::string detail;
      const bool pass = command == "--family-smoke"
          ? a12::run_family_smoke(&detail) : a12::run_shared_smoke(&detail);
      std::cout << (pass ? "PASS " : "FAIL ") << detail << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--emit-manifest") {
      if (argc != 3) { usage(argv[0]); return 2; }
      std::string reason;
      if (!a12::structural_preflight(cases, &reason) || !a12::freshness_audit(cases, &reason))
        throw std::runtime_error(reason);
      write_file(argv[2], a12::manifest_json(cases));
      std::cout << a12::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-a1") {
      if (argc != 3) { usage(argv[0]); return 2; }
      write_file(argv[2], a12::a1_freeze_json(cases));
      std::cout << "A1_METADATA_WRITTEN " << a12::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-a2") {
      if (argc != 6) { usage(argv[0]); return 2; }
      write_file(argv[2], a12::a2_freeze_json(cases, argv[3], argv[4], argv[5]));
      std::cout << "A2_METADATA_WRITTEN " << a12::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--run") {
      if (argc != 6) { usage(argv[0]); return 2; }
      const auto a2 = read_file(argv[2]);
      if (field(a2, "manifest_digest") != a12::manifest_digest(cases) ||
          a2.find("\"post_freeze_semantic_edits\": 0") == std::string::npos)
        throw std::runtime_error("invalid A2 freeze identity");
      auto summary = a12::run_scientific_evaluation(cases);
      summary.a2_commit = environment_or("OPFORGE_ATTEMPT12_A2_COMMIT", field(a2, "a2_commit"));
      summary.a2_tree = environment_or("OPFORGE_ATTEMPT12_A2_TREE", field(a2, "a2_tree"));
      summary.a1_commit = field(a2, "a1_commit");
      summary.a1_tree = field(a2, "a1_tree");
      summary.binary_sha256 = field(a2, "binary_sha256");
      summary.lean = field(a2, "lean");
      a12::write_ledger(summary, argv[3]);
      a12::write_report_json(summary, argv[4]);
      a12::write_report_markdown(summary, argv[5]);
      std::cout << summary.scientific_verdict << '\n'
                << summary.release_decision << '\n'
                << "RAW_SOLVED=" << summary.raw_solved
                << " CAUSAL=" << (summary.causal_proved + summary.causal_falsified)
                << " SHARED_CAUSAL_ROOT=" << summary.aggregate.shared_causal_root_target_proved << "/6"
                << " REPLAY=" << summary.full_replay_matches << "/" << summary.full_replay_total << '\n';
      return summary.scientific_verdict ==
                 "V3_8D_ATTEMPT12_FINAL_FRESH_RELEASE_CANDIDATE_EVALUATION_COMPLETED" ||
             summary.scientific_verdict == "V3_9_BLOCKED_GENERALIZATION_WEAK" ||
             summary.scientific_verdict == "V3_9_BLOCKED_PRODUCTION_FAMILY_THRESHOLD" ? 0 : 1;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
