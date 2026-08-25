#include "attempt13.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace {

namespace a13 = opforge::evaluation::v38d_attempt13;
namespace release = opforge::evaluation::v38d_release;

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

std::string env_or(const char* name, const std::string& fallback = {}) {
  const char* value = std::getenv(name);
  return value && *value ? value : fallback;
}

std::string field(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\"";
  const auto begin = text.find(marker);
  if (begin == std::string::npos) return {};
  const auto colon = text.find(':', begin + marker.size());
  if (colon == std::string::npos) return {};
  const auto quote = text.find('"', colon + 1);
  if (quote == std::string::npos) return {};
  const auto end = text.find('"', quote + 1);
  return end == std::string::npos ? std::string{} : text.substr(quote + 1, end - quote - 1);
}

bool zero_field(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\"";
  const auto begin = text.find(marker);
  if (begin == std::string::npos) return false;
  const auto colon = text.find(':', begin + marker.size());
  if (colon == std::string::npos) return false;
  const auto value = text.substr(colon + 1, text.find_first_of(",}\n", colon + 1) - colon - 1);
  const auto trimmed = value.find_first_not_of(" \t\r");
  return trimmed != std::string::npos &&
      (value.substr(trimmed, 1) == "0" || value.substr(trimmed, 3) == "\"0\"");
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --emit-manifest PATH\n"
            << "  " << executable << " --emit-a1 PATH\n"
            << "  " << executable << " --emit-a2 PATH A1_COMMIT A1_TREE BINARY_SHA256\n"
            << "  " << executable << " --run A2 LEDGER REPORT_JSON REPORT_MD AUDIT_JSON AUDIT_MD\n";
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 2) {
      usage(argv[0]);
      return 2;
    }
    const auto command = std::string(argv[1]);
    const auto cases = a13::build_cases();
    if (command == "--preflight") {
      std::string reason;
      std::size_t overlap = 0;
      const bool pass = a13::structural_preflight(cases, &reason) &&
          a13::freshness_audit(cases, &overlap, &reason);
      if (!pass) std::cerr << reason << " overlap=" << overlap << '\n';
      std::cout << (pass ? "PREFLIGHT_PASS_72_72_FRESH" : "PREFLIGHT_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--emit-manifest") {
      if (argc != 3) { usage(argv[0]); return 2; }
      std::string reason;
      std::size_t overlap = 0;
      if (!a13::structural_preflight(cases, &reason) ||
          !a13::freshness_audit(cases, &overlap, &reason))
        throw std::runtime_error(reason);
      write_file(argv[2], a13::manifest_json(cases));
      std::cout << a13::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-a1") {
      if (argc != 3) { usage(argv[0]); return 2; }
      write_file(argv[2], a13::a1_freeze_json(cases));
      std::cout << "A1_METADATA_WRITTEN " << a13::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-a2") {
      if (argc != 6) { usage(argv[0]); return 2; }
      write_file(argv[2], a13::a2_freeze_json(cases, argv[3], argv[4], argv[5]));
      std::cout << "A2_METADATA_WRITTEN " << a13::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--run") {
      if (argc != 8) { usage(argv[0]); return 2; }
      const auto a2 = read_file(argv[2]);
      const auto manifest = field(a2, "manifest_digest");
      if (manifest != a13::manifest_digest(cases) ||
          !zero_field(a2, "a1_to_a2_semantic_source_diff") ||
          !zero_field(a2, "a1_to_a2_executable_affecting_source_diff") ||
          !zero_field(a2, "post_freeze_semantic_edits") ||
          !zero_field(a2, "production_changes"))
        throw std::runtime_error("invalid A2 freeze identity");

      const auto provenance = a13::provenance_for(manifest);
      const auto inputs = a13::frozen_inputs(cases, provenance);
      // This is the sole Attempt #13 benchmark invocation.  The canonical
      // template owns production execution, projection, reconstruction, and scoring.
      const auto report = release::run_future_attempt_template(inputs);
      const bool self_tests_pass = env_or("OPFORGE_ATTEMPT13_SELF_TESTS") == "PASS";
      const auto summary = a13::adjudicate(
          cases, provenance, report,
          env_or("OPFORGE_ATTEMPT13_A1_COMMIT", field(a2, "a1_commit")),
          env_or("OPFORGE_ATTEMPT13_A1_TREE", field(a2, "a1_tree")),
          env_or("OPFORGE_ATTEMPT13_A2_COMMIT", "pending-report-commit"),
          env_or("OPFORGE_ATTEMPT13_A2_TREE", "pending-report-tree"),
          field(a2, "binary_sha256"), self_tests_pass);
      a13::write_ledger(cases, report, summary, argv[3]);
      a13::write_report_json(cases, report, summary, argv[4]);
      a13::write_report_markdown(cases, report, summary, argv[5]);
      a13::write_audit_json(cases, report, summary, argv[6]);
      a13::write_audit_markdown(summary, argv[7]);
      std::cout << summary.evaluation_verdict << '\n'
                << summary.release_verdict << '\n'
                << "RAW_SOLVED=" << summary.raw_solved
                << " RAW_PROVED=" << summary.raw_proved
                << " RAW_FALSIFIED=" << summary.raw_falsified
                << " CAUSAL_PROVED=" << summary.causal_proved
                << " EXACT=" << summary.exact
                << " SHARED_CAUSAL_ROOT=" << summary.shared_causal_root_proved << "/6"
                << " REPLAY=" << summary.full_replay_matches << "/"
                << summary.full_replay_total << '\n';
      return 0;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
