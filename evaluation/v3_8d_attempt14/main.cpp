#include "attempt14.hpp"
#include "../v3_8d_evaluator_hardening/hardening.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <unistd.h>

namespace {

namespace a14 = opforge::evaluation::v38d_attempt14;
namespace release = opforge::evaluation::v38d_release;
namespace hardening = opforge::evaluation::v38d_hardening;

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read " + path);
  return std::string(std::istreambuf_iterator<char>(input),
                     std::istreambuf_iterator<char>());
}

void write_file(const std::string& path, const std::string& value) {
  std::ofstream output(path);
  if (!output) throw std::runtime_error("cannot write " + path);
  output << value;
}

std::string env_or(const char* name, const std::string& fallback) {
  const auto* value = std::getenv(name);
  return value == nullptr ? fallback : std::string(value);
}

struct Attempt14A2Validation {
  bool valid{false};
  std::string error;
  std::string a1_commit;
  std::string a1_tree;
  std::string binary_sha256;
};

const hardening::Json* json_field(const hardening::Json& root,
                                  const std::string& key,
                                  std::string* error) {
  if (root.kind != hardening::Json::Kind::Object) {
    if (error) *error = "A2 root is not an object";
    return nullptr;
  }
  const auto it = root.object.find(key);
  if (it == root.object.end()) {
    if (error) *error = "A2 missing required field: " + key;
    return nullptr;
  }
  return &it->second;
}

bool json_string(const hardening::Json& root, const std::string& key,
                 std::string& out, std::string* error,
                 bool require_nonempty = true) {
  const auto* value = json_field(root, key, error);
  if (!value) return false;
  if (value->kind != hardening::Json::Kind::String) {
    if (error) *error = "A2 field is not a string: " + key;
    return false;
  }
  if (require_nonempty && value->scalar.empty()) {
    if (error) *error = "A2 string field is empty: " + key;
    return false;
  }
  out = value->scalar;
  return true;
}

bool json_exact_string(const hardening::Json& root, const std::string& key,
                      const std::string& expected, std::string* error) {
  std::string actual;
  if (!json_string(root, key, actual, error)) return false;
  if (actual != expected) {
    if (error) *error = "A2 field has unexpected value: " + key;
    return false;
  }
  return true;
}

bool json_exact_number(const hardening::Json& root, const std::string& key,
                      const std::string& expected, std::string* error) {
  const auto* value = json_field(root, key, error);
  if (!value) return false;
  if (value->kind != hardening::Json::Kind::Number || value->scalar != expected) {
    if (error) *error = "A2 numeric field has unexpected value: " + key;
    return false;
  }
  return true;
}

bool json_exact_bool(const hardening::Json& root, const std::string& key,
                    bool expected, std::string* error) {
  const auto* value = json_field(root, key, error);
  if (!value) return false;
  if (value->kind != hardening::Json::Kind::Bool || value->boolean != expected) {
    if (error) *error = "A2 boolean field has unexpected value: " + key;
    return false;
  }
  return true;
}

bool hex_string_of_length(const std::string& value, std::size_t length) {
  if (value.size() != length) return false;
  return std::all_of(value.begin(), value.end(), [](unsigned char ch) {
    return (ch >= '0' && ch <= '9') ||
           (ch >= 'a' && ch <= 'f') ||
           (ch >= 'A' && ch <= 'F');
  });
}

Attempt14A2Validation validate_a2_freeze(
    const std::string& path,
    const std::vector<a14::CaseDefinition>& frozen_cases) {
  Attempt14A2Validation result;
  std::string text;
  try {
    text = read_file(path);
  } catch (const std::exception& error) {
    result.error = error.what();
    return result;
  }
  if (text.empty()) {
    result.error = "A2 input is empty";
    return result;
  }

  std::string parse_error;
  const auto parsed = hardening::Json::parse(text, &parse_error);
  if (!parsed) {
    result.error = "A2 malformed JSON: " + parse_error;
    return result;
  }
  const auto& root = *parsed;
  constexpr std::array<const char*, 16> kExpectedFields = {
      "schema", "generation_seed", "manifest_digest", "a1_commit", "a1_tree",
      "binary_sha256", "fixture_reachability_preflight", "self_tests_pass",
      "tested_production_commit", "tested_production_tree", "canonical_evaluator_commit",
      "canonical_evaluator_tree", "a1_to_a2_semantic_source_diff",
      "a1_to_a2_executable_affecting_source_diff", "post_freeze_semantic_edits",
      "production_changes"};
  if (root.kind != hardening::Json::Kind::Object ||
      root.object.size() != kExpectedFields.size()) {
    result.error = "A2 schema has missing or unexpected fields";
    return result;
  }
  for (const auto* key : kExpectedFields) {
    if (root.object.find(key) == root.object.end()) {
      result.error = "A2 schema is missing field: " + std::string(key);
      return result;
    }
  }
  for (const auto& [key, value] : root.object) {
    (void)value;
    if (std::find(kExpectedFields.begin(), kExpectedFields.end(), key) ==
        kExpectedFields.end()) {
      result.error = "A2 schema has unexpected field: " + key;
      return result;
    }
  }

  std::string ignored;
  if (!json_exact_string(root, "schema", "opforge-v3.8d-attempt14-a2-freeze-v1",
                         &result.error) ||
      !json_string(root, "generation_seed", ignored, &result.error) ||
      !json_exact_string(root, "manifest_digest", a14::manifest_digest(frozen_cases),
                         &result.error) ||
      !json_string(root, "a1_commit", result.a1_commit, &result.error) ||
      !json_string(root, "a1_tree", result.a1_tree, &result.error) ||
      !json_string(root, "binary_sha256", result.binary_sha256, &result.error) ||
      !json_exact_bool(root, "fixture_reachability_preflight", true, &result.error) ||
      !json_exact_bool(root, "self_tests_pass", true, &result.error) ||
      !json_string(root, "tested_production_commit", ignored, &result.error) ||
      !json_string(root, "tested_production_tree", ignored, &result.error) ||
      !json_string(root, "canonical_evaluator_commit", ignored, &result.error) ||
      !json_string(root, "canonical_evaluator_tree", ignored, &result.error) ||
      !json_exact_number(root, "a1_to_a2_semantic_source_diff", "0", &result.error) ||
      !json_exact_number(root, "a1_to_a2_executable_affecting_source_diff", "0",
                         &result.error) ||
      !json_exact_number(root, "post_freeze_semantic_edits", "0", &result.error) ||
      !json_exact_number(root, "production_changes", "0", &result.error)) {
    return result;
  }
  if (!hex_string_of_length(result.a1_commit, 40)) {
    result.error = "A2 a1_commit is not a 40-character hexadecimal commit";
    return result;
  }
  if (!hex_string_of_length(result.a1_tree, 40)) {
    result.error = "A2 a1_tree is not a 40-character hexadecimal tree";
    return result;
  }
  if (!hex_string_of_length(result.binary_sha256, 64)) {
    result.error = "A2 binary_sha256 is not a 64-character hexadecimal digest";
    return result;
  }
  result.valid = true;
  return result;
}

bool validator_regression_test(const std::vector<a14::CaseDefinition>& cases,
                               std::string* reason) {
  const auto stem = std::string("/tmp/opforge_v3_8d_attempt14_validator_regression_") +
                    std::to_string(static_cast<long long>(::getpid()));
  const auto nonempty_path = stem + ".txt";
  const auto empty_path = stem + ".empty";
  const auto missing_path = stem + ".missing";
  const auto json_path = stem + ".json";
  const auto malformed_path = stem + ".malformed";
  const auto valid_path = stem + ".valid";
  const auto cleanup = [&] {
    std::remove(nonempty_path.c_str());
    std::remove(empty_path.c_str());
    std::remove(missing_path.c_str());
    std::remove(json_path.c_str());
    std::remove(malformed_path.c_str());
    std::remove(valid_path.c_str());
  };
  try {
    cleanup();
    const std::string known_content = "attempt14-validator-regression\\ncontent";
    write_file(nonempty_path, known_content);
    if (read_file(nonempty_path) != known_content)
      throw std::runtime_error("nonempty content mismatch");
    write_file(empty_path, "");
    if (!read_file(empty_path).empty())
      throw std::runtime_error("empty readable file mismatch");
    bool missing_rejected = false;
    try {
      (void)read_file(missing_path);
    } catch (const std::exception&) {
      missing_rejected = true;
    }
    if (!missing_rejected) throw std::runtime_error("missing file was accepted");
    const std::string json_content = "{\"probe\":\"ok\",\"count\":7}\n";
    write_file(json_path, json_content);
    if (read_file(json_path) != json_content)
      throw std::runtime_error("nonempty JSON content mismatch");
    const auto valid_a2 = a14::a2_freeze_json(
        cases, std::string(40, 'a'), std::string(40, 'b'), std::string(64, 'c'));
    write_file(valid_path, valid_a2);
    if (!validate_a2_freeze(valid_path, cases).valid)
      throw std::runtime_error("valid A2 was rejected");
    const auto require_rejected = [&](const std::string& mutated,
                                      const std::string& label) {
      write_file(malformed_path, mutated);
      if (validate_a2_freeze(malformed_path, cases).valid)
        throw std::runtime_error(label + " was accepted");
    };
    const auto mutate_once = [&](const std::string& needle,
                                 const std::string& replacement) {
      auto mutated = valid_a2;
      const auto position = mutated.find(needle);
      if (position == std::string::npos)
        throw std::runtime_error("regression mutation needle missing: " + needle);
      mutated.replace(position, needle.size(), replacement);
      return mutated;
    };
    require_rejected(mutate_once("\"manifest_digest\"", "\"missing_manifest_digest\""),
                     "missing manifest_digest");
    require_rejected(
        mutate_once("\"self_tests_pass\":true", "\"self_tests_pass\":\"true\""),
        "wrong-type self_tests_pass");
    require_rejected(
        mutate_once("\"manifest_digest\":\"" + a14::manifest_digest(cases) + "\"",
                    "\"manifest_digest\":\"wrong-manifest\""),
        "wrong manifest");
    require_rejected(mutate_once("\"production_changes\":0",
                                 "\"production_changes\":1"),
                     "nonzero production_changes");
    require_rejected(
        mutate_once("\"fixture_reachability_preflight\":true",
                    "\"fixture_reachability_preflight\":false"),
        "false fixture_reachability_preflight");
    require_rejected(mutate_once("\"self_tests_pass\":true",
                                 "\"self_tests_pass\":false"),
                     "false self_tests_pass");
    write_file(malformed_path, "{\"schema\":");
    if (validate_a2_freeze(malformed_path, cases).valid)
      throw std::runtime_error("malformed JSON was accepted");
    if (validate_a2_freeze(empty_path, cases).valid)
      throw std::runtime_error("empty A2 was accepted");
    cleanup();
    if (reason) reason->clear();
    return true;
  } catch (const std::exception& error) {
    cleanup();
    if (reason) *reason = error.what();
    return false;
  }
}

void usage(const char* executable) {
  std::cerr << "usage:\n"
            << "  " << executable << " --preflight\n"
            << "  " << executable << " --self-test\n"
            << "  " << executable << " --validator-self-test\n"
            << "  " << executable << " --emit-manifest PATH\n"
            << "  " << executable << " --emit-a1 PATH\n"
            << "  " << executable << " --emit-a2 PATH A1_COMMIT A1_TREE BINARY_SHA256\n"
            << "  " << executable << " --validate-a2 PATH\n"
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
    if (command == "--validator-self-test") {
      std::string reason;
      const bool pass = validator_regression_test(cases, &reason);
      if (!pass) std::cerr << reason << '\n';
      std::cout << (pass ? "VALIDATOR_REGRESSION_PASS" : "VALIDATOR_REGRESSION_FAIL") << '\n';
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
    if (command == "--validate-a2") {
      if (argc != 3) { usage(argv[0]); return 2; }
      const auto validation = validate_a2_freeze(argv[2], cases);
      if (!validation.valid) {
        std::cerr << "A2_VALIDATION_FAIL: " << validation.error << '\n';
        return 1;
      }
      std::cout << "A2_VALIDATION_PASS\n"
                << "primary cases executed = 0\n";
      return 0;
    }
    if (command == "--run") {
      if (argc != 8) { usage(argv[0]); return 2; }
      const auto validation = validate_a2_freeze(argv[2], cases);
      if (!validation.valid)
        throw std::runtime_error("invalid Attempt #14 A2 freeze identity: " + validation.error);
      const auto provenance = a14::provenance_for(a14::manifest_digest(cases));
      // The sole full benchmark invocation. All execution, projection,
      // serialization, reconstruction, and scoring remain in the canonical template.
      const auto report = release::run_future_attempt_template(
          a14::frozen_inputs(cases, provenance));
      const auto summary = a14::adjudicate(
          cases, provenance, report, validation.a1_commit, validation.a1_tree,
          env_or("OPFORGE_ATTEMPT14_A2_COMMIT", "pending-report-commit"),
          env_or("OPFORGE_ATTEMPT14_A2_TREE", "pending-report-tree"),
          validation.binary_sha256, true);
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
