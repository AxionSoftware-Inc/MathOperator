#include "attempt14.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace {

namespace a14 = opforge::evaluation::v38d_attempt14;
namespace release = opforge::evaluation::v38d_release;

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read " + path);
  return {std::istreambuf_iterator<char>(), std::istreambuf_iterator<char>()};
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
  const auto colon = text.find(':', begin + marker.size());
  if (colon == std::string::npos) return {};
  const auto quote = text.find('"', colon + 1);
  if (quote == std::string::npos) return {};
  const auto end = text.find('"', quote + 1);
  return end == std::string::npos ? std::string{} : text.substr(quote + 1, end - quote - 1);
}

std::string env_or(const char* name, const std::string& fallback) {
  const auto* value = std::getenv(name);
  return value == nullptr ? fallback : std::string(value);
}

bool zero_field(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\"";
  const auto begin = text.find(marker);
  if (begin == std::string::npos) return false;
  const auto colon = text.find(':', begin + marker.size());
  if (colon == std::string::npos) return false;
  const auto end = text.find_first_of(",}\n", colon + 1);
  const auto value = text.substr(colon + 1, end - colon - 1);
  const auto trimmed = value.find_first_not_of(" \t\r");
  return trimmed != std::string::npos &&
      (value.substr(trimmed, 1) == "0" || value.substr(trimmed, 4) == "false");
}

bool true_field(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\"";
  const auto begin = text.find(marker);
  if (begin == std::string::npos) return false;
  const auto colon = text.find(':', begin + marker.size());
  if (colon == std::string::npos) return false;
  const auto end = text.find_first_of(",}\n", colon + 1);
  const auto value = text.substr(colon + 1, end - colon - 1);
  const auto trimmed = value.find_first_not_of(" \t\r");
  return trimmed != std::string::npos && value.substr(trimmed, 4) == "true";
}

bool exact_json_scalar(const std::string& text, const std::string& key,
                      const std::string& scalar) {
  return text.find("\"" + key + "\":" + scalar) != std::string::npos;
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --self-test\n"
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
    const auto cases = a14::build_cases();
    if (command == "--preflight") {
      std::string reason;
      std::size_t overlap = 0;
      const bool pass = a14::structural_preflight(cases, &reason) &&
          a14::freshness_audit(cases, &overlap, &reason) &&
          a14::reachability_preflight(cases, &reason);
      if (!pass) std::cerr << reason << " overlap=" << overlap << '\n';
      std::cout << (pass ? "PREFLIGHT_PASS_72_72_FRESH_REACHABILITY_VALIDATED"
                         : "PREFLIGHT_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--self-test") {
      std::string reason;
      const bool pass = a14::self_tests(cases, &reason);
      if (!pass) std::cerr << reason << '\n';
      std::cout << (pass ? "SELF_TEST_PASS" : "SELF_TEST_FAIL") << '\n';
      return pass ? 0 : 1;
    }
    if (command == "--emit-manifest") {
      if (argc != 3) { usage(argv[0]); return 2; }
      std::string reason;
      std::size_t overlap = 0;
      if (!a14::structural_preflight(cases, &reason) ||
          !a14::freshness_audit(cases, &overlap, &reason) ||
          !a14::reachability_preflight(cases, &reason))
        throw std::runtime_error(reason);
      write_file(argv[2], a14::manifest_json(cases));
      std::cout << a14::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-a1") {
      if (argc != 3) { usage(argv[0]); return 2; }
      std::string reason;
      std::size_t overlap = 0;
      if (!a14::structural_preflight(cases, &reason) ||
          !a14::freshness_audit(cases, &overlap, &reason) ||
          !a14::reachability_preflight(cases, &reason) ||
          !a14::self_tests(cases, &reason))
        throw std::runtime_error(reason);
      write_file(argv[2], a14::a1_freeze_json(cases));
      std::cout << "A1_METADATA_WRITTEN " << a14::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--emit-a2") {
      if (argc != 6) { usage(argv[0]); return 2; }
      write_file(argv[2], a14::a2_freeze_json(cases, argv[3], argv[4], argv[5]));
      std::cout << "A2_METADATA_WRITTEN " << a14::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--run") {
      if (argc != 8) { usage(argv[0]); return 2; }
      const auto a2 = read_file(argv[2]);
      const auto expected_manifest = a14::manifest_digest(cases);
      if (a2.find("\"manifest_digest\":\"" + expected_manifest + "\"") ==
              std::string::npos ||
          !exact_json_scalar(a2, "a1_to_a2_semantic_source_diff", "0") ||
          !exact_json_scalar(a2, "a1_to_a2_executable_affecting_source_diff", "0") ||
          !exact_json_scalar(a2, "post_freeze_semantic_edits", "0") ||
          !exact_json_scalar(a2, "production_changes", "0") ||
          !exact_json_scalar(a2, "fixture_reachability_preflight", "true") ||
          !exact_json_scalar(a2, "self_tests_pass", "true"))
        throw std::runtime_error("invalid Attempt #14 A2 freeze identity");
      const auto provenance = a14::provenance_for(a14::manifest_digest(cases));
      // The sole full benchmark invocation. All execution, projection,
      // serialization, reconstruction, and scoring remain in the canonical template.
      const auto report = release::run_future_attempt_template(
          a14::frozen_inputs(cases, provenance));
      const auto summary = a14::adjudicate(
          cases, provenance, report, field(a2, "a1_commit"), field(a2, "a1_tree"),
          env_or("OPFORGE_ATTEMPT14_A2_COMMIT", "pending-report-commit"),
          env_or("OPFORGE_ATTEMPT14_A2_TREE", "pending-report-tree"),
          field(a2, "binary_sha256"), true);
      a14::write_ledger(cases, report, summary, argv[3]);
      a14::write_report_json(cases, report, summary, argv[4]);
      a14::write_report_markdown(cases, report, summary, argv[5]);
      a14::write_audit_json(summary, argv[6]);
      a14::write_audit_markdown(summary, argv[7]);
      std::cout << summary.evaluation_verdict << '\n'
                << summary.release_verdict << '\n'
                << "RAW_TARGET_PROVED=" << summary.raw_target_proved
                << " RAW_TARGET_FALSIFIED=" << summary.raw_target_falsified
                << " SCIENTIFIC_CONTRACT_SUCCESS=" << summary.scientific_contract_success_count << "/72"
                << " REPLAY=" << summary.full_replay_matches << "/72\n";
      return 0;
    }
    usage(argv[0]);
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "ERROR: " << error.what() << '\n';
    return 1;
  }
}
