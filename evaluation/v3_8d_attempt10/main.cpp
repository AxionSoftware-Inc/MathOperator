#include "attempt10.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace {

namespace a10 = opforge::evaluation::v38d_attempt10;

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

std::string json_string(const std::string& text, const std::string& key) {
  const std::string marker = "\"" + key + "\"";
  auto cursor = text.find(marker);
  while (cursor != std::string::npos) {
    auto position = text.find(':', cursor + marker.size());
    if (position == std::string::npos) return {};
    while (++position < text.size() && (text[position] == ' ' || text[position] == '\n' || text[position] == '\r' || text[position] == '\t')) {}
    if (position >= text.size() || text[position] != '"') return {};
    const auto begin = ++position;
    const auto end = text.find('"', begin);
    return end == std::string::npos ? std::string{} : text.substr(begin, end - begin);
  }
  return {};
}

bool freeze_valid(const std::string& path, const std::string& digest) {
  const auto text = read_file(path);
  return text.find("\"base_commit\": \"e4856eecc05686004c2dfa7395bc032300a40ac2\"") != std::string::npos &&
      text.find("\"base_tree\": \"0fb80e0984c24ac51b693b2fa3966d4264062afd\"") != std::string::npos &&
      text.find("\"evaluator_hardening_commit\": \"ac0b771a40a3382b486b51f28df15e82d3df8715\"") != std::string::npos &&
      text.find("\"post_manifest_executable_edits\": 0") != std::string::npos &&
      json_string(text, "manifest_digest") == digest;
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --family-smoke\n"
            << "  " << executable << " --shared-smoke\n"
            << "  " << executable << " --emit-manifest PATH\n"
            << "  " << executable << " --emit-freeze PATH MANIFEST_COMMIT MANIFEST_TREE BINARY_SHA256\n"
            << "  " << executable << " --run FREEZE LEDGER REPORT_JSON REPORT_MD\n";
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 2) { usage(argv[0]); return 2; }
    const std::string command = argv[1];
    if (command == "--preflight") {
      const auto cases = a10::build_cases(true);
      std::string reason;
      const bool pass = a10::preflight_validate(cases, &reason);
      if (!pass) std::cerr << reason << '\n';
      std::cout << (pass ? "PREFLIGHT_PASS_72_72" : "PREFLIGHT_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--family-smoke" || command == "--shared-smoke") {
      std::string detail;
      const bool pass = command == "--family-smoke"
          ? a10::run_family_smoke(&detail)
          : a10::run_shared_smoke(&detail);
      std::cout << (pass ? "PASS " : "FAIL ") << detail << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--emit-manifest") {
      if (argc != 3) { usage(argv[0]); return 2; }
      const auto cases = a10::build_cases(true);
      std::string reason;
      if (!a10::preflight_validate(cases, &reason)) throw std::runtime_error(reason);
      write_file(argv[2], a10::manifest_json(cases));
      std::cout << a10::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-freeze") {
      if (argc != 6) { usage(argv[0]); return 2; }
      const auto cases = a10::build_cases(true);
      write_file(argv[2], a10::freeze_json(cases, argv[3], argv[4], argv[5]));
      std::cout << "FREEZE_WRITTEN " << a10::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--run") {
      if (argc != 6) { usage(argv[0]); return 2; }
      const auto cases = a10::build_cases(true);
      if (!freeze_valid(argv[2], a10::manifest_digest(cases))) throw std::runtime_error("invalid A2 freeze identity");
      auto summary = a10::run_evaluation(cases);
      const auto freeze = read_file(argv[2]);
      summary.manifest_commit = json_string(freeze, "manifest_commit");
      summary.manifest_tree = json_string(freeze, "manifest_tree");
      summary.binary_sha256 = json_string(freeze, "evaluation_binary_sha256");
      summary.lean_version = json_string(freeze, "lean");
      a10::write_ledger(summary, argv[3]);
      a10::write_report_json(summary, argv[4]);
      a10::write_report_markdown(summary, argv[5]);
      std::cout << summary.scientific_verdict << '\n'
                << summary.release_decision << '\n'
                << "RAW_SOLVED=" << summary.raw_solved
                << " CAUSAL_PROVED=" << summary.causal_proved
                << " CAUSAL_FALSIFIED=" << summary.causal_falsified
                << " SHARED_ACTIVATION=" << summary.aggregate.shared_activation << "/6"
                << " SHARED_CAUSAL_ROOT=" << summary.aggregate.shared_causal_root_target_proved << "/6"
                << " REPLAY=" << summary.replay_matches << "/" << summary.replay_total << '\n';
      return summary.release_decision == "V3_READY_FOR_V3_9_PRODUCTION_FREEZE" ||
             summary.release_decision == "V3_9_BLOCKED_GENERALIZATION_WEAK" ||
             summary.release_decision == "V3_9_BLOCKED_PRODUCTION_FAMILY_THRESHOLD" ? 0 : 1;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
