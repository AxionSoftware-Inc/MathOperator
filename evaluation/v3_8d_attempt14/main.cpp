#include "attempt14.hpp"
#include "../v3_8d_evaluator_hardening/hardening.hpp"

#include <algorithm>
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
namespace provenance = opforge::evaluation::v38d_provenance;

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
  std::string a1_metadata_sha256;
  std::string a2_metadata_sha256;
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

Attempt14A2Validation validate_a2_freeze(
    const std::string& path, const std::string& a1_path,
    const std::string& binary_path,
    const std::vector<a14::CaseDefinition>& frozen_cases) {
  Attempt14A2Validation result;
  std::string a1_text, text;
  try {
    a1_text = read_file(a1_path);
    text = read_file(path);
  } catch (const std::exception& error) {
    result.error = error.what();
    return result;
  }
  if (a1_text.empty() || text.empty()) {
    result.error = a1_text.empty() ? "A1 input is empty" : "A2 input is empty";
    return result;
  }

  std::string parse_error;
  const auto a1_parsed = hardening::Json::parse(a1_text, &parse_error);
  if (!a1_parsed) {
    result.error = "A1 malformed JSON: " + parse_error;
    return result;
  }
  const auto parsed = hardening::Json::parse(text, &parse_error);
  if (!parsed) {
    result.error = "A2 malformed JSON: " + parse_error;
    return result;
  }
  const auto exact_keys = [&](const hardening::Json& root,
                              const std::vector<std::string>& keys,
                              const std::string& label) {
    if (root.kind != hardening::Json::Kind::Object || root.object.size() != keys.size()) {
      result.error = label + " schema has missing or unexpected fields";
      return false;
    }
    for (const auto& key : keys)
      if (root.object.find(key) == root.object.end()) {
        result.error = label + " schema is missing field: " + key;
        return false;
      }
    return true;
  };
  const std::vector<std::string> a1_keys = {
      "schema", "generation_seed", "manifest_digest", "case_count", "family_count",
      "cases_per_family", "fixture_reachability_preflight", "self_tests_pass",
      "tested_production_commit", "tested_production_tree", "canonical_evaluator_commit",
      "canonical_evaluator_tree", "a1_source_commit", "a1_source_tree",
      "production_paths_sha256", "evaluator_paths_sha256", "fixture_source_sha256",
      "solver_entrypoint", "post_manifest_semantic_edits", "production_changes"};
  const std::vector<std::string> a2_keys = {
      "schema", "generation_seed", "manifest_digest", "a1_source_commit", "a1_source_tree",
      "a1_metadata_sha256", "binary_sha256", "fixture_reachability_preflight",
      "self_tests_pass", "tested_production_commit", "tested_production_tree",
      "canonical_evaluator_commit", "canonical_evaluator_tree", "production_paths_sha256",
      "evaluator_paths_sha256", "fixture_source_sha256", "a1_to_a2_semantic_source_diff",
      "a1_to_a2_executable_affecting_source_diff", "post_freeze_semantic_edits",
      "production_changes"};
  if (!exact_keys(*a1_parsed, a1_keys, "A1") || !exact_keys(*parsed, a2_keys, "A2"))
    return result;
  const auto& source = provenance::authoritative_frozen_source_identity();
  const auto source_fields = [&](const hardening::Json& root, bool a1) {
    return json_exact_string(root, "tested_production_commit", source.source_commit, &result.error) &&
        json_exact_string(root, "tested_production_tree", source.source_tree, &result.error) &&
        json_exact_string(root, "canonical_evaluator_commit", source.source_commit, &result.error) &&
        json_exact_string(root, "canonical_evaluator_tree", source.source_tree, &result.error) &&
        json_exact_string(root, "production_paths_sha256", source.production_paths_sha256, &result.error) &&
        json_exact_string(root, "evaluator_paths_sha256", source.evaluator_paths_sha256, &result.error) &&
        json_exact_string(root, "fixture_source_sha256", source.fixture_source_sha256, &result.error) &&
        (!a1 || (json_exact_string(root, "a1_source_commit", source.source_commit, &result.error) &&
                 json_exact_string(root, "a1_source_tree", source.source_tree, &result.error)));
  };
  std::string ignored;
  if (!json_exact_string(*a1_parsed, "schema", "opforge-v3.8d-attempt14-a1-freeze-v2",
                         &result.error) ||
      !json_string(*a1_parsed, "generation_seed", ignored, &result.error) ||
      !json_exact_string(*a1_parsed, "manifest_digest", a14::manifest_digest(frozen_cases),
                         &result.error) ||
      !json_exact_number(*a1_parsed, "case_count", "72", &result.error) ||
      !json_exact_number(*a1_parsed, "family_count", "12", &result.error) ||
      !json_exact_number(*a1_parsed, "cases_per_family", "6", &result.error) ||
      !json_exact_bool(*a1_parsed, "fixture_reachability_preflight", true, &result.error) ||
      !json_exact_bool(*a1_parsed, "self_tests_pass", true, &result.error) ||
      !source_fields(*a1_parsed, true) ||
      !json_exact_string(*a1_parsed, "solver_entrypoint", "run_future_attempt_template",
                         &result.error) ||
      !json_exact_number(*a1_parsed, "post_manifest_semantic_edits", "0", &result.error) ||
      !json_exact_number(*a1_parsed, "production_changes", "0", &result.error)) {
    return result;
  }
  if (!provenance::sha256_file(a1_path, result.a1_metadata_sha256, &result.error)) return result;
  std::string observed_binary_sha256;
  if (!provenance::sha256_file(binary_path, observed_binary_sha256, &result.error)) return result;
  if (!json_exact_string(*parsed, "schema", "opforge-v3.8d-attempt14-a2-freeze-v2",
                         &result.error) ||
      !json_string(*parsed, "generation_seed", ignored, &result.error) ||
      !json_exact_string(*parsed, "manifest_digest", a14::manifest_digest(frozen_cases),
                         &result.error) ||
      !json_exact_string(*parsed, "a1_source_commit", source.source_commit, &result.error) ||
      !json_exact_string(*parsed, "a1_source_tree", source.source_tree, &result.error) ||
      !json_exact_string(*parsed, "a1_metadata_sha256", result.a1_metadata_sha256, &result.error) ||
      !json_string(*parsed, "binary_sha256", result.binary_sha256, &result.error) ||
      !json_exact_bool(*parsed, "fixture_reachability_preflight", true, &result.error) ||
      !json_exact_bool(*parsed, "self_tests_pass", true, &result.error) ||
      !source_fields(*parsed, false) ||
      !json_exact_number(*parsed, "a1_to_a2_semantic_source_diff", "0", &result.error) ||
      !json_exact_number(*parsed, "a1_to_a2_executable_affecting_source_diff", "0",
                         &result.error) ||
      !json_exact_number(*parsed, "post_freeze_semantic_edits", "0", &result.error) ||
      !json_exact_number(*parsed, "production_changes", "0", &result.error)) {
    return result;
  }
  if (!provenance::is_hex_digest(result.binary_sha256, 64) ||
      result.binary_sha256 != observed_binary_sha256) {
    result.error = "A2 binary_sha256 does not match the frozen executable";
    return result;
  }
  if (!provenance::sha256_file(path, result.a2_metadata_sha256, &result.error)) return result;
  result.valid = true;
  return result;
}

bool validator_regression_test(const std::vector<a14::CaseDefinition>& cases,
                               const std::string& binary_path,
                               std::string* reason) {
  const auto stem = std::string("/tmp/opforge_v3_8d_attempt14_validator_regression_") +
                    std::to_string(static_cast<long long>(::getpid()));
  const auto nonempty_path = stem + ".txt";
  const auto empty_path = stem + ".empty";
  const auto missing_path = stem + ".missing";
  const auto json_path = stem + ".json";
  const auto malformed_path = stem + ".malformed";
  const auto a1_path = stem + ".a1";
  const auto valid_path = stem + ".valid";
  const auto cleanup = [&] {
    std::remove(nonempty_path.c_str());
    std::remove(empty_path.c_str());
    std::remove(missing_path.c_str());
    std::remove(json_path.c_str());
    std::remove(malformed_path.c_str());
    std::remove(a1_path.c_str());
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
    const auto valid_a1 = a14::a1_freeze_json(cases);
    write_file(a1_path, valid_a1);
    std::string a1_sha256, binary_sha256;
    if (!provenance::sha256_file(a1_path, a1_sha256) ||
        !provenance::sha256_file(binary_path, binary_sha256))
      throw std::runtime_error("cannot compute canonical A1/binary digest");
    const auto valid_a2 = a14::a2_freeze_json(cases, a1_sha256, binary_sha256);
    write_file(valid_path, valid_a2);
    if (!validate_a2_freeze(valid_path, a1_path, binary_path, cases).valid)
      throw std::runtime_error("valid A2 was rejected");
    const auto require_rejected = [&](const std::string& mutated,
                                      const std::string& label) {
      write_file(malformed_path, mutated);
      if (validate_a2_freeze(malformed_path, a1_path, binary_path, cases).valid)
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
    const auto& source = provenance::authoritative_frozen_source_identity();
    require_rejected(
        mutate_once("\"tested_production_commit\":\"" + source.source_commit + "\"",
                    "\"tested_production_commit\":\"6e1cac0d9d1b05d3f95ed3b7ce2f932360787574\""),
        "stale production identity");
    require_rejected(
        mutate_once("\"tested_production_tree\":\"" + source.source_tree + "\"",
                    "\"tested_production_tree\":\"0000000000000000000000000000000000000000\""),
        "wrong production tree");
    require_rejected(
        mutate_once("\"canonical_evaluator_commit\":\"" + source.source_commit + "\"",
                    "\"canonical_evaluator_commit\":\"8933af6b399da80e3b7ec4ec56e8b444fa4034ba\""),
        "stale evaluator identity");
    require_rejected(
        mutate_once("\"canonical_evaluator_tree\":\"" + source.source_tree + "\"",
                    "\"canonical_evaluator_tree\":\"0000000000000000000000000000000000000000\""),
        "wrong evaluator tree");
    require_rejected(
        mutate_once("\"binary_sha256\":\"" + binary_sha256 + "\"",
                    "\"binary_sha256\":\"" + std::string(64, '0') + "\""),
        "wrong binary SHA-256");
    require_rejected(
        mutate_once("\"production_paths_sha256\":\"" + source.production_paths_sha256 + "\"",
                    "\"production_paths_sha256\":\"" + std::string(64, '0') + "\""),
        "production path mutation after freeze");
    require_rejected(
        mutate_once("\"evaluator_paths_sha256\":\"" + source.evaluator_paths_sha256 + "\"",
                    "\"evaluator_paths_sha256\":\"" + std::string(64, '0') + "\""),
        "evaluator path mutation after freeze");
    write_file(malformed_path, "{\"schema\":");
    if (validate_a2_freeze(malformed_path, a1_path, binary_path, cases).valid)
      throw std::runtime_error("malformed JSON was accepted");
    if (validate_a2_freeze(empty_path, a1_path, binary_path, cases).valid)
      throw std::runtime_error("empty A2 was accepted");
    if (validate_a2_freeze("evaluation/v3_8d_attempt14_final_fresh_a2.json",
                           "evaluation/v3_8d_attempt14_final_fresh_a1.json",
                           binary_path, cases).valid)
      throw std::runtime_error("historical stale-provenance A2 was accepted");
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
            << "  " << executable << " --emit-a2 PATH A1_METADATA\n"
            << "  " << executable << " --validate-a2 PATH A1_METADATA\n"
            << "  " << executable << " --run A2 A1_METADATA LEDGER REPORT_JSON REPORT_MD AUDIT_JSON AUDIT_MD\n";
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
      const bool pass = validator_regression_test(cases, argv[0], &reason);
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
      if (argc != 4) { usage(argv[0]); return 2; }
      std::string a1_metadata_sha256, binary_sha256, error;
      if (!provenance::sha256_file(argv[3], a1_metadata_sha256, &error) ||
          !provenance::sha256_file(argv[0], binary_sha256, &error))
        throw std::runtime_error(error);
      write_file(argv[2], a14::a2_freeze_json(cases, a1_metadata_sha256, binary_sha256));
      std::cout << "A2_METADATA_WRITTEN " << a14::manifest_digest(cases) << '\n';
      return 0;
    }
    if (command == "--validate-a2") {
      if (argc != 4) { usage(argv[0]); return 2; }
      const auto validation = validate_a2_freeze(argv[2], argv[3], argv[0], cases);
      if (!validation.valid) {
        std::cerr << "A2_VALIDATION_FAIL: " << validation.error << '\n';
        return 1;
      }
      std::cout << "A2_VALIDATION_PASS\n"
                << "primary cases executed = 0\n";
      return 0;
    }
    if (command == "--run") {
      if (argc != 9) { usage(argv[0]); return 2; }
      const auto validation = validate_a2_freeze(argv[2], argv[3], argv[0], cases);
      if (!validation.valid)
        throw std::runtime_error("invalid Attempt #14 A2 freeze identity: " + validation.error);
      const auto evaluation_provenance = a14::provenance_for(
          a14::manifest_digest(cases), validation.a1_metadata_sha256,
          validation.a2_metadata_sha256, validation.binary_sha256);
      // The sole full benchmark invocation. All execution, projection,
      // serialization, reconstruction, and scoring remain in the canonical template.
      const auto report = release::run_future_attempt_template(
          a14::frozen_inputs(cases, evaluation_provenance));
      const auto& source = provenance::authoritative_frozen_source_identity();
      const auto summary = a14::adjudicate(
          cases, evaluation_provenance, report, source.source_commit, source.source_tree,
          env_or("OPFORGE_ATTEMPT14_A2_COMMIT", "pending-report-commit"),
          env_or("OPFORGE_ATTEMPT14_A2_TREE", "pending-report-tree"),
          validation.binary_sha256, true);
      a14::write_ledger(cases, report, summary, argv[4]);
      a14::write_report_json(cases, report, summary, argv[5]);
      a14::write_report_markdown(cases, report, summary, argv[6]);
      a14::write_audit_json(summary, argv[7]);
      a14::write_audit_markdown(summary, argv[8]);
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
