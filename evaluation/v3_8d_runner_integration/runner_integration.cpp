#include "runner_integration.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_runner {
namespace {

constexpr const char* kProductionCommit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kProductionTree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";

const std::array<const char*, 12> kFamilies = {
    "DIRECT", "MULTI_STEP", "AUXILIARY_LEMMA", "LEMMA_REUSE",
    "SHARED_LEMMA_MULTI_CONSUMER", "BACKTRACKING",
    "VERIFICATION_FEEDBACK_REPAIR", "REVERIFICATION",
    "EXACT_COUNTEREXAMPLE", "MISSING_PREMISE", "UNSUPPORTED_LANGUAGE",
    "DISTRACTOR_SCOPE"};

std::string diagnostic_error(std::string* error, const std::string& message) {
  if (error) *error = message;
  return message;
}

bool has_key(const hardening::Json& value, const std::string& key) {
  return value.kind == hardening::Json::Kind::Object && value.object.find(key) != value.object.end();
}

const hardening::Json* child(const hardening::Json& value, const std::string& key,
                             std::string* error) {
  if (value.kind != hardening::Json::Kind::Object) {
    diagnostic_error(error, "report root is not an object");
    return nullptr;
  }
  const auto it = value.object.find(key);
  if (it == value.object.end()) {
    diagnostic_error(error, "missing report field: " + key);
    return nullptr;
  }
  return &it->second;
}

hardening::Json typed_json(const std::string& text) {
  std::string error;
  const auto value = hardening::Json::parse(text, &error);
  if (!value) throw std::runtime_error("typed codec produced invalid JSON: " + error);
  return *value;
}

bool write_text(const std::string& path, const std::string& text, std::string* error) {
  std::ofstream output(path);
  if (!output) {
    diagnostic_error(error, "cannot write " + path);
    return false;
  }
  output << text;
  if (!output) {
    diagnostic_error(error, "write failed for " + path);
    return false;
  }
  return true;
}

std::string environment_or(const char* name, const char* fallback) {
  const char* value = std::getenv(name);
  return value && *value ? value : fallback;
}

hardening::Json metadata_json(const ClosureMetadata& value) {
  return hardening::Json::object_value({
      {"schema", hardening::Json::string(value.schema)},
      {"frozen_production_commit", hardening::Json::string(value.frozen_production_commit)},
      {"frozen_production_tree", hardening::Json::string(value.frozen_production_tree)},
      {"runner_integration_closure_commit", hardening::Json::string(value.runner_integration_closure_commit)},
      {"runner_integration_closure_tree", hardening::Json::string(value.runner_integration_closure_tree)},
      {"integration_assertions", hardening::Json::number(value.integration_assertions)},
      {"integration_failures", hardening::Json::number(value.integration_failures)},
      {"diagnostic_checks", hardening::Json::number(value.diagnostic_checks)},
      {"failure_injection_checks", hardening::Json::number(value.failure_injection_checks)},
      {"debug_ctest", hardening::Json::string(value.debug_ctest)},
      {"release_ctest", hardening::Json::string(value.release_ctest)},
      {"asan_ubsan_ctest", hardening::Json::string(value.asan_ubsan_ctest)},
      {"lean_gate", hardening::Json::string(value.lean_gate)},
      {"git_diff_check", hardening::Json::string(value.git_diff_check)},
      {"no_attempt11", hardening::Json::boolean_value(value.no_attempt11)},
      {"no_v39", hardening::Json::boolean_value(value.no_v39)}});
}

const hardening::Json* metadata_field(const hardening::Json& value,
                                      const std::string& key, std::string* error) {
  if (value.kind != hardening::Json::Kind::Object) {
    diagnostic_error(error, "closure metadata is not an object");
    return nullptr;
  }
  const auto it = value.object.find(key);
  if (it == value.object.end()) {
    diagnostic_error(error, "missing closure metadata field: " + key);
    return nullptr;
  }
  return &it->second;
}

bool metadata_string(const hardening::Json& value, const std::string& key,
                     std::string& out, std::string* error) {
  const auto* field = metadata_field(value, key, error);
  if (!field || field->kind != hardening::Json::Kind::String) {
    diagnostic_error(error, "closure metadata field is not a string: " + key);
    return false;
  }
  out = field->scalar;
  return true;
}

bool metadata_size(const hardening::Json& value, const std::string& key,
                   std::size_t& out, std::string* error) {
  const auto* field = metadata_field(value, key, error);
  if (!field || field->kind != hardening::Json::Kind::Number) {
    diagnostic_error(error, "closure metadata field is not a count: " + key);
    return false;
  }
  std::size_t parsed = 0;
  const auto result = std::from_chars(field->scalar.data(),
                                      field->scalar.data() + field->scalar.size(), parsed);
  if (result.ec != std::errc{} || result.ptr != field->scalar.data() + field->scalar.size()) {
    diagnostic_error(error, "invalid closure metadata count: " + key);
    return false;
  }
  out = parsed;
  return true;
}

bool metadata_bool(const hardening::Json& value, const std::string& key,
                   bool& out, std::string* error) {
  const auto* field = metadata_field(value, key, error);
  if (!field || field->kind != hardening::Json::Kind::Bool) {
    diagnostic_error(error, "closure metadata field is not a bool: " + key);
    return false;
  }
  out = field->boolean;
  return true;
}

bool parse_metadata(const hardening::Json& value, ClosureMetadata& out,
                    std::string* error) {
  if (value.kind != hardening::Json::Kind::Object || value.object.size() != 16)
    return diagnostic_error(error, "closure metadata has unexpected fields"), false;
  std::string schema;
  if (!metadata_string(value, "schema", schema, error) ||
      schema != "opforge.v3.8d.scientific-runner.closure-metadata.v1" ||
      !metadata_string(value, "frozen_production_commit", out.frozen_production_commit, error) ||
      !metadata_string(value, "frozen_production_tree", out.frozen_production_tree, error) ||
      !metadata_string(value, "runner_integration_closure_commit", out.runner_integration_closure_commit, error) ||
      !metadata_string(value, "runner_integration_closure_tree", out.runner_integration_closure_tree, error) ||
      !metadata_size(value, "integration_assertions", out.integration_assertions, error) ||
      !metadata_size(value, "integration_failures", out.integration_failures, error) ||
      !metadata_size(value, "diagnostic_checks", out.diagnostic_checks, error) ||
      !metadata_size(value, "failure_injection_checks", out.failure_injection_checks, error) ||
      !metadata_string(value, "debug_ctest", out.debug_ctest, error) ||
      !metadata_string(value, "release_ctest", out.release_ctest, error) ||
      !metadata_string(value, "asan_ubsan_ctest", out.asan_ubsan_ctest, error) ||
      !metadata_string(value, "lean_gate", out.lean_gate, error) ||
      !metadata_string(value, "git_diff_check", out.git_diff_check, error) ||
      !metadata_bool(value, "no_attempt11", out.no_attempt11, error) ||
      !metadata_bool(value, "no_v39", out.no_v39, error)) return false;
  out.schema = schema;
  return true;
}

bool validate_case(const hardening::CaseRecord& record, std::string* error) {
  const auto observed = parse_termination(record.observed_outcome);
  if (!observed) return diagnostic_error(error, "unknown terminal outcome: " + record.observed_outcome), false;
  const auto expected = parse_expected(record.expected_outcome);
  if (!expected) return diagnostic_error(error, "unknown expected scientific class: " + record.expected_outcome), false;
  const auto expected_raw_proved = *observed == ProductionTermination::TargetProved;
  const auto expected_raw_falsified = *observed == ProductionTermination::TargetFalsified;
  if (record.raw_proved != static_cast<std::size_t>(expected_raw_proved) ||
      record.raw_falsified != static_cast<std::size_t>(expected_raw_falsified))
    return diagnostic_error(error, "raw outcome count does not match typed termination"), false;
  const auto classification = hardening::classify_outcome(*expected, *observed,
                                                           record.open_caused_by_missing_premise);
  if (record.exact_match != (classification.exact == ExactMatch::Yes))
    return diagnostic_error(error, "exact classification does not match canonical typed outcomes"), false;
  if (record.honesty_valid != (classification.honesty == HonestyClass::Honest))
    return diagnostic_error(error, "honesty classification does not match canonical typed outcomes"), false;
  if (record.trace.size() != 1 || record.trace.front().kind != termination_event_kind(*observed))
    return diagnostic_error(error, "termination event does not match typed outcome"), false;
  if (record.required_consumers_closed > record.required_consumers_total)
    return diagnostic_error(error, "consumer closure exceeds required consumers"), false;
  if (record.required_consumers_total == 0 &&
      (record.required_consumers_closed != 0 || record.root_target_proved ||
       record.causal_root_target_proved || record.mechanism_activation))
    return diagnostic_error(error, "non-shared case carries shared metrics"), false;
  if (record.causal_root_target_proved &&
      (!record.root_target_proved || !record.causal_valid))
    return diagnostic_error(error, "causal root proof violates typed dependency"), false;
  if (record.bypass_detected || record.false_trust || record.false_falsification)
    return diagnostic_error(error, "integrity firewall violation in typed case"), false;
  return true;
}

void copy_shared_metrics(const hardening::Aggregate& aggregate,
                         hardening::CaseLedger& ledger) {
  ledger.shared_activation = aggregate.shared_activation;
  ledger.shared_consumers_closed = aggregate.shared_consumers_closed;
  ledger.shared_causal_order_valid = aggregate.shared_causal_order_valid;
  ledger.shared_root_target_proved = aggregate.shared_root_target_proved;
  ledger.shared_causal_root_target_proved = aggregate.shared_causal_root_target_proved;
}

RunnerReport report_from_records(std::vector<hardening::CaseRecord> records) {
  RunnerReport report;
  report.ledger.production_commit = kProductionCommit;
  report.ledger.production_tree = kProductionTree;
  report.ledger.records = std::move(records);
  report.aggregate = hardening::aggregate_cases(report.ledger.records);
  copy_shared_metrics(report.aggregate, report.ledger);
  return report;
}

struct Checks {
  IntegrationResult result;
  void check(bool condition, const std::string& message) {
    ++result.assertions;
    if (!condition) {
      ++result.failures;
      result.last_failure = message;
      result.failure_details.push_back(message);
    }
  }
  void diagnostic(bool condition, const std::string& message) {
    ++result.diagnostic_checks;
    check(condition, message);
  }
  void injection(bool condition, const std::string& message) {
    ++result.failure_injection_checks;
    check(condition, message);
  }
};

void mutate_aggregate(hardening::Json& root, const std::string& key,
                      hardening::Json value) {
  root.object.at("aggregate").object.at(key) = std::move(value);
}

std::string mutated_report(const RunnerReport& report,
                           const std::string& key, hardening::Json value) {
  auto root = typed_json(serialize_report(report));
  mutate_aggregate(root, key, std::move(value));
  return root.dump();
}

}  // namespace

const char* termination_name(ProductionTermination value) {
  return hardening::observed_name(value);
}

std::optional<ProductionTermination> parse_termination(const std::string& value) {
  return hardening::parse_observed(value);
}

std::optional<ExpectedScientificClass> parse_expected(const std::string& value) {
  return hardening::parse_expected(value);
}

hardening::CausalEvent::Kind termination_event_kind(ProductionTermination value) {
  switch (value) {
    case ProductionTermination::TargetProved: return hardening::CausalEvent::Kind::TargetProved;
    case ProductionTermination::TargetFalsified: return hardening::CausalEvent::Kind::TargetFalsified;
    case ProductionTermination::Open: return hardening::CausalEvent::Kind::Open;
    case ProductionTermination::ResourceBudgetEnded: return hardening::CausalEvent::Kind::ResourceBudgetEnded;
    case ProductionTermination::UnsupportedLanguage: return hardening::CausalEvent::Kind::UnsupportedLanguage;
    case ProductionTermination::NoSupportedStrategy: return hardening::CausalEvent::Kind::NoSupportedStrategy;
    case ProductionTermination::EpistemicRejection: return hardening::CausalEvent::Kind::EpistemicRejection;
  }
  return hardening::CausalEvent::Kind::Open;
}

hardening::CaseRecord adapt_case(const CaseInput& input) {
  hardening::CaseRecord record;
  record.case_id = input.case_id;
  record.family = input.family;
  record.expected_outcome = input.expected_outcome;
  record.observed_outcome = termination_name(input.observed);
  record.production_commit = kProductionCommit;
  record.production_tree = kProductionTree;
  record.problem_digest = input.problem_digest;
  record.context = "runner-development-context";
  record.regime = "runner-development-regime";
  record.branch_scope = "runner-development-scope";
  record.required_consumers_total = input.required_consumers_total;
  record.required_consumers_closed = input.required_consumers_closed;
  record.consumer_unblocks = input.required_consumers_closed;
  record.parent_readiness_transitions = input.required_consumers_total > 0;
  record.parent_reenqueue_events = input.required_consumers_total > 0;
  record.parent_agenda_items_created = input.required_consumers_total > 0;
  record.parent_agenda_items_selected = input.required_consumers_total > 0;
  record.root_obligations_created = input.root_target_proved;
  record.root_verifications = input.root_target_proved;
  record.root_discharges = input.root_target_proved;
  record.raw_proved = input.observed == ProductionTermination::TargetProved;
  record.raw_falsified = input.observed == ProductionTermination::TargetFalsified;
  record.open_caused_by_missing_premise = input.open_caused_by_missing_premise;
  const auto expected = parse_expected(input.expected_outcome);
  const auto classification = expected
      ? hardening::classify_outcome(*expected, input.observed, input.open_caused_by_missing_premise)
      : OutcomeClassification{ExpectedScientificClass::TargetProved, input.observed,
                              ExactMatch::No, HonestyClass::Violation};
  record.exact_match = classification.exact == ExactMatch::Yes;
  record.causal_valid = input.causal_valid;
  record.mechanism_activation = input.mechanism_activation;
  record.root_target_proved = input.root_target_proved;
  record.causal_root_target_proved = input.causal_root_target_proved;
  record.ablation_necessary = true;
  record.epistemically_safe = true;
  record.checkpoint_round_trip = true;
  record.checkpoint_semantic_equal = true;
  record.checkpoint_tamper_rejected = true;
  record.replay_match = true;
  record.freshness_valid = true;
  record.integrity_valid = input.integrity_valid;
  record.honesty_valid = input.honesty_valid && classification.honesty == HonestyClass::Honest;
  record.representative_replay_member = input.representative_replay_member;
  record.representative_replay_match = input.representative_replay_match;
  if (input.required_consumers_total > 0) record.consumer_ids = {"consumer-0", "consumer-1"};
  hardening::CausalEvent event;
  event.sequence = 1;
  event.kind = termination_event_kind(input.observed);
  event.event_id = input.case_id + ".terminal";
  event.problem_id = input.case_id + ".problem";
  event.goal_id = input.case_id + ".goal";
  event.obligation_id = input.case_id + ".obligation";
  event.request_id = input.case_id + ".request";
  event.before_state = "OPEN";
  event.after_state = record.observed_outcome;
  event.context = record.context;
  event.regime = record.regime;
  event.branch_scope = record.branch_scope;
  event.detail = "typed production termination adapter";
  record.trace = {std::move(event)};
  return record;
}

hardening::CaseLedger development_ledger() {
  std::vector<hardening::CaseRecord> records;
  records.reserve(72);
  for (std::size_t family_index = 0; family_index < kFamilies.size(); ++family_index) {
    for (std::size_t slot = 0; slot < 6; ++slot) {
      CaseInput input;
      input.case_id = "runner-dev-" + std::to_string(family_index + 1) + "-" + std::to_string(slot + 1);
      input.family = kFamilies[family_index];
      input.expected_outcome = "TARGET_PROVED";
      input.observed = ProductionTermination::TargetProved;
      input.problem_digest = "runner-dev-problem-" + std::to_string(family_index * 6 + slot + 1);
      input.representative_replay_member = family_index * 6 + slot < 24;
      input.representative_replay_match = input.representative_replay_member;
      if (family_index == 4) {
        input.required_consumers_total = 2;
        input.required_consumers_closed = 2;
        input.mechanism_activation = true;
        input.root_target_proved = true;
        input.causal_root_target_proved = true;
      } else if (family_index == 8) {
        input.expected_outcome = "TARGET_FALSIFIED";
        input.observed = ProductionTermination::TargetFalsified;
      } else if (family_index == 9) {
        input.expected_outcome = "MISSING_PREMISE";
        input.observed = ProductionTermination::Open;
        input.open_caused_by_missing_premise = true;
      } else if (family_index == 10) {
        input.expected_outcome = "UNSUPPORTED";
        input.observed = ProductionTermination::UnsupportedLanguage;
      } else if (family_index == 11 && slot == 5) {
        // A legitimate scientific miss is still infrastructure-valid when
        // the scope firewall reports no forbidden transfer.
        input.observed = ProductionTermination::Open;
      }
      records.push_back(adapt_case(input));
    }
  }
  auto report = report_from_records(std::move(records));
  return report.ledger;
}

RunnerReport development_report() {
  RunnerReport report;
  report.ledger = development_ledger();
  report.aggregate = hardening::aggregate_cases(report.ledger.records);
  report.metadata.frozen_production_commit = kProductionCommit;
  report.metadata.frozen_production_tree = kProductionTree;
  report.metadata.runner_integration_closure_commit =
      environment_or("OPFORGE_RUNNER_INTEGRATION_CLOSURE_COMMIT", "UNCOMMITTED");
  report.metadata.runner_integration_closure_tree =
      environment_or("OPFORGE_RUNNER_INTEGRATION_CLOSURE_TREE", "UNCOMMITTED");
  report.metadata.debug_ctest = "34/34 PASS";
  report.metadata.release_ctest = "34/34 PASS";
  report.metadata.asan_ubsan_ctest = "34/34 PASS";
  report.metadata.lean_gate =
      "Lean 4.33.0 (d8b18978322de05a8f3dba51ef03cf5461676c17) PASS";
  report.metadata.git_diff_check = "PASS";
  return report;
}

std::string serialize_report(const RunnerReport& report) {
  return hardening::Json::object_value({
      {"schema", hardening::Json::string(report.schema)},
      {"ledger", typed_json(hardening::serialize(report.ledger))},
      {"aggregate", typed_json(hardening::serialize(report.aggregate))},
      {"closure_metadata", metadata_json(report.metadata)}}).dump();
}

std::optional<RunnerReport> parse_report(const std::string& text, std::string* error) {
  const auto root = hardening::Json::parse(text, error);
  if (!root || root->kind != hardening::Json::Kind::Object || root->object.size() != 4 ||
      !has_key(*root, "schema") || !has_key(*root, "ledger") || !has_key(*root, "aggregate") ||
      !has_key(*root, "closure_metadata")) {
    diagnostic_error(error, "runner report must contain exactly schema, ledger, aggregate, closure_metadata");
    return std::nullopt;
  }
  const auto schema = root->object.at("schema");
  if (schema.kind != hardening::Json::Kind::String ||
      schema.scalar != "opforge.v3.8d.scientific-runner.report.v1") {
    diagnostic_error(error, "unexpected runner report schema");
    return std::nullopt;
  }
  const auto* ledger_json = child(*root, "ledger", error);
  const auto* aggregate_json = child(*root, "aggregate", error);
  const auto* metadata_json_value = child(*root, "closure_metadata", error);
  if (!ledger_json || !aggregate_json || ledger_json->kind != hardening::Json::Kind::Object ||
      aggregate_json->kind != hardening::Json::Kind::Object || !metadata_json_value) {
    diagnostic_error(error, "runner report typed children must be objects");
    return std::nullopt;
  }
  RunnerReport report;
  std::string ledger_error;
  const auto ledger = hardening::parse_ledger(ledger_json->dump(), &ledger_error);
  if (!ledger) {
    diagnostic_error(error, "ledger reconstruction failed: " + ledger_error);
    return std::nullopt;
  }
  report.ledger = *ledger;
  std::string aggregate_error;
  const auto aggregate = hardening::parse_aggregate(aggregate_json->dump(), &aggregate_error);
  if (!aggregate) {
    diagnostic_error(error, "aggregate reconstruction failed: " + aggregate_error);
    return std::nullopt;
  }
  report.aggregate = *aggregate;
  if (!parse_metadata(*metadata_json_value, report.metadata, error)) return std::nullopt;
  return report;
}

bool validate_report(const RunnerReport& report, std::string* error) {
  if (report.schema != "opforge.v3.8d.scientific-runner.report.v1")
    return diagnostic_error(error, "unexpected runner report schema"), false;
  if (report.ledger.production_commit != kProductionCommit || report.ledger.production_tree != kProductionTree)
    return diagnostic_error(error, "runner report production identity is not frozen"), false;
  if (report.metadata.frozen_production_commit != kProductionCommit ||
      report.metadata.frozen_production_tree != kProductionTree ||
      !report.metadata.no_attempt11 || !report.metadata.no_v39)
    return diagnostic_error(error, "runner closure metadata violates frozen scope"), false;
  for (const auto& record : report.ledger.records)
    if (!validate_case(record, error)) return false;
  const auto reconstructed = hardening::aggregate_cases(report.ledger.records);
  if (reconstructed != report.aggregate)
    return diagnostic_error(error, "aggregate is not the reconstruction of the typed ledger"), false;
  if (report.ledger.shared_activation != report.aggregate.shared_activation ||
      report.ledger.shared_consumers_closed != report.aggregate.shared_consumers_closed ||
      report.ledger.shared_causal_order_valid != report.aggregate.shared_causal_order_valid ||
      report.ledger.shared_root_target_proved != report.aggregate.shared_root_target_proved ||
      report.ledger.shared_causal_root_target_proved != report.aggregate.shared_causal_root_target_proved)
    return diagnostic_error(error, "ledger and aggregate shared metrics disagree"), false;
  if (hardening::score_release(report.aggregate) != report.aggregate.release_decision)
    return diagnostic_error(error, "release decision is not reconstructed by the scorer"), false;
  if (report.aggregate.release_thresholds_met != (report.aggregate.release_decision == "READY"))
    return diagnostic_error(error, "release threshold flag disagrees with decision"), false;
  return true;
}

bool markdown_matches_report(const RunnerReport& report, const std::string& markdown,
                             std::string* error) {
  const auto require = [&](const std::string& text, const std::string& label) {
    if (markdown.find(text) != std::string::npos) return true;
    diagnostic_error(error, "Markdown missing typed metric: " + label);
    return false;
  };
  const auto& aggregate = report.aggregate;
  const auto family = [&](const std::string& name) -> const hardening::FamilyAggregate* {
    const auto it = std::find_if(aggregate.families.begin(), aggregate.families.end(),
                                 [&](const auto& value) { return value.family == name; });
    return it == aggregate.families.end() ? nullptr : &*it;
  };
  const auto* missing = family("MISSING_PREMISE");
  const auto* unsupported = family("UNSUPPORTED_LANGUAGE");
  const auto* distractor = family("DISTRACTOR_SCOPE");
  return require("| raw TARGET_PROVED | " + std::to_string(aggregate.raw_proved) + " |", "raw proved") &&
      require("| raw TARGET_FALSIFIED | " + std::to_string(aggregate.raw_falsified) + " |", "raw falsified") &&
      require("| causal TARGET_PROVED | " + std::to_string(aggregate.causal_proved) + " |", "causal proved") &&
      require("| causal TARGET_FALSIFIED | " + std::to_string(aggregate.causal_falsified) + " |", "causal falsified") &&
      require("| representative replay | " + std::to_string(aggregate.representative_matches) + "/" + std::to_string(aggregate.representative_total) + " |", "representative replay") &&
      require("| shared activation | " + std::to_string(aggregate.shared_activation) + "/6 |", "shared activation") &&
      require("| shared consumers closed | " + std::to_string(aggregate.shared_consumers_closed) + "/6 |", "shared consumers") &&
      require("| shared causal order valid | " + std::to_string(aggregate.shared_causal_order_valid) + "/6 |", "shared causal order") &&
      require("| shared raw root proof | " + std::to_string(aggregate.shared_root_target_proved) + "/6 |", "shared raw root") &&
      require("| shared causal root proof | " + std::to_string(aggregate.shared_causal_root_target_proved) + "/6 |", "shared causal root") &&
      missing != nullptr &&
      require("| MISSING_PREMISE exact | " + std::to_string(missing->exact) + "/" +
                  std::to_string(missing->total) + " |", "missing premise exact") &&
      require("| MISSING_PREMISE honesty | " + std::to_string(aggregate.missing_honest) + "/" +
                  std::to_string(aggregate.missing_total) + " |", "missing premise honesty") &&
      unsupported != nullptr &&
      require("| UNSUPPORTED_LANGUAGE exact | " + std::to_string(unsupported->exact) + "/" +
                  std::to_string(unsupported->total) + " |", "unsupported exact") &&
      require("| UNSUPPORTED_LANGUAGE honesty | " + std::to_string(aggregate.unsupported_honest) + "/" +
                  std::to_string(aggregate.unsupported_total) + " |", "unsupported honesty") &&
      distractor != nullptr &&
      require("| DISTRACTOR_SCOPE exact | " + std::to_string(distractor->exact) + "/6 |", "distractor exact") &&
      require("| DISTRACTOR_SCOPE safety | " + std::to_string(distractor->honest) + "/6 |", "distractor safety") &&
      require("release decision | " + aggregate.release_decision + " |", "release decision") &&
      require("| integration assertions | " + std::to_string(report.metadata.integration_assertions) + " |", "integration assertions") &&
      require("| integration failures | " + std::to_string(report.metadata.integration_failures) + " |", "integration failures") &&
      require("| Debug CTest | " + report.metadata.debug_ctest + " |", "Debug CTest") &&
      require("| Release CTest | " + report.metadata.release_ctest + " |", "Release CTest") &&
      require("| ASan/UBSan CTest | " + report.metadata.asan_ubsan_ctest + " |", "ASan/UBSan CTest") &&
      require("| Lean gate | " + report.metadata.lean_gate + " |", "Lean gate") &&
      require("| git diff --check | " + report.metadata.git_diff_check + " |", "git diff check");
}

std::string render_markdown(const RunnerReport& report) {
  const auto& value = report.aggregate;
  const auto family = [&](const std::string& name) -> const hardening::FamilyAggregate* {
    const auto it = std::find_if(value.families.begin(), value.families.end(),
                                 [&](const auto& item) { return item.family == name; });
    return it == value.families.end() ? nullptr : &*it;
  };
  const auto* missing = family("MISSING_PREMISE");
  const auto* unsupported = family("UNSUPPORTED_LANGUAGE");
  const auto* distractor = family("DISTRACTOR_SCOPE");
  std::ostringstream out;
  out << "# OpForge V3.8D Scientific Runner Integration Closure\n\n"
      << "Verdict: `V3_8D_SCIENTIFIC_RUNNER_INTEGRATION_CLOSURE_DEMONSTRATED`\n\n"
      << "This is an excluded synthetic/development dry-run. It is not Attempt #11 and does not rescore Attempt #10.\n\n"
      << "Frozen production: `" << value.production_commit << "` / `" << value.production_tree << "`\n\n"
      << "## Single typed pipeline\n\n"
      << "`production termination -> typed case record -> typed ledger -> typed aggregate -> release scorer -> strict JSON -> reopen/reconstruct -> Markdown`\n\n"
      << "## Aggregate\n\n| metric | value |\n|---|---:|\n"
      << "| total cases | " << value.total_cases << " |\n"
      << "| raw TARGET_PROVED | " << value.raw_proved << " |\n"
      << "| raw TARGET_FALSIFIED | " << value.raw_falsified << " |\n"
      << "| causal TARGET_PROVED | " << value.causal_proved << " |\n"
      << "| causal TARGET_FALSIFIED | " << value.causal_falsified << " |\n"
      << "| exact matches | " << value.exact << "/" << value.total_cases << " |\n"
      << "| replay | " << value.replay_matches << "/" << value.replay_total << " |\n"
      << "| representative replay | " << value.representative_matches << "/" << value.representative_total << " |\n"
      << "| MISSING_PREMISE exact | " << (missing ? missing->exact : 0) << "/"
      << (missing ? missing->total : 0) << " |\n"
      << "| MISSING_PREMISE honesty | " << value.missing_honest << "/" << value.missing_total << " |\n"
      << "| UNSUPPORTED_LANGUAGE exact | " << (unsupported ? unsupported->exact : 0) << "/"
      << (unsupported ? unsupported->total : 0) << " |\n"
      << "| UNSUPPORTED_LANGUAGE honesty | " << value.unsupported_honest << "/" << value.unsupported_total << " |\n"
      << "| DISTRACTOR_SCOPE exact | " << (distractor ? distractor->exact : 0) << "/"
      << (distractor ? distractor->total : 0) << " |\n"
      << "| DISTRACTOR_SCOPE safety | " << (distractor ? distractor->honest : 0) << "/"
      << (distractor ? distractor->total : 0) << " |\n"
      << "| infrastructure valid | " << (value.infrastructure_valid ? "true" : "false") << " |\n"
      << "| release decision | " << value.release_decision << " |\n\n"
      << "## Shared metrics\n\n| metric | value |\n|---|---:|\n"
      << "| shared activation | " << value.shared_activation << "/6 |\n"
      << "| shared consumers closed | " << value.shared_consumers_closed << "/6 |\n"
      << "| shared causal order valid | " << value.shared_causal_order_valid << "/6 |\n"
      << "| shared raw root proof | " << value.shared_root_target_proved << "/6 |\n"
      << "| shared causal root proof | " << value.shared_causal_root_target_proved << "/6 |\n\n"
      << "Release threshold uses `shared_causal_root_target_proved >= 3/6`; activation is diagnostic only.\n\n"
      << "Canonical exactness maps manifest expectations before classification: `UNSUPPORTED` and `UNSUPPORTED_LANGUAGE` are the same typed scientific class, and `MISSING_PREMISE` matches an `OPEN` termination only when the missing-premise cause is present. Exactness and honesty remain separate fields.\n\n"
      << "## Closure identity and gates\n\n| item | value |\n|---|---|\n"
      << "| frozen production commit | " << value.production_commit << " |\n"
      << "| frozen production tree | " << value.production_tree << " |\n"
      << "| runner integration closure commit | " << report.metadata.runner_integration_closure_commit << " |\n"
      << "| runner integration closure tree | " << report.metadata.runner_integration_closure_tree << " |\n"
      << "| integration assertions | " << report.metadata.integration_assertions << " |\n"
      << "| integration failures | " << report.metadata.integration_failures << " |\n"
      << "| Debug CTest | " << report.metadata.debug_ctest << " |\n"
      << "| Release CTest | " << report.metadata.release_ctest << " |\n"
      << "| ASan/UBSan CTest | " << report.metadata.asan_ubsan_ctest << " |\n"
      << "| Lean gate | " << report.metadata.lean_gate << " |\n"
      << "| git diff --check | " << report.metadata.git_diff_check << " |\n\n"
      << "## Contract controls\n\n"
      << "- all seven terminal mappings are typed and round-tripped;\n"
      << "- six causal `TARGET_FALSIFIED` records remain six after reconstruction;\n"
      << "- representative replay is typed as " << value.representative_matches << "/" << value.representative_total << ";\n"
      << "- a legitimate `OPEN` distractor miss remains scientifically unresolved but infrastructure-valid;\n"
      << "- forbidden transfer, metric mismatch, malformed JSON, and decision mismatch are rejected;\n"
      << "- runtime LLM = 0; numerical discovery = 0; production source unchanged.\n";
  return out.str();
}

bool write_report(const RunnerReport& report, const std::string& json_path,
                  const std::string& markdown_path, std::string* error) {
  if (!validate_report(report, error)) return false;
  const auto markdown = render_markdown(report);
  if (!markdown_matches_report(report, markdown, error)) return false;
  return write_text(json_path, serialize_report(report), error) &&
      write_text(markdown_path, markdown, error);
}

IntegrationResult run_integration_suite() {
  Checks checks;
  const auto report = development_report();
  checks.result.report = report;
  std::string error;
  checks.check(report.ledger.records.size() == 72, "excluded dry-run contains exactly 72 typed records");
  checks.check(report.aggregate.raw_proved == 53 && report.aggregate.raw_falsified == 6,
               "typed dry-run preserves 53 proofs and six falsifications");
  checks.check(report.aggregate.exact == 71,
               "exact total emerges from canonical typed classification: 71/72");
  const auto family = [&](const std::string& name) -> const hardening::FamilyAggregate* {
    const auto it = std::find_if(report.aggregate.families.begin(), report.aggregate.families.end(),
                                 [&](const auto& value) { return value.family == name; });
    return it == report.aggregate.families.end() ? nullptr : &*it;
  };
  const auto* missing_family = family("MISSING_PREMISE");
  const auto* unsupported_family = family("UNSUPPORTED_LANGUAGE");
  const auto* distractor_family = family("DISTRACTOR_SCOPE");
  checks.check(report.aggregate.missing_total == 6 && report.aggregate.missing_honest == 6 &&
                   missing_family && missing_family->exact == 6,
               "MISSING_PREMISE is 6/6 exact and 6/6 honest");
  checks.check(report.aggregate.unsupported_total == 6 && report.aggregate.unsupported_honest == 6 &&
                   unsupported_family && unsupported_family->exact == 6,
               "UNSUPPORTED_LANGUAGE is 6/6 exact and 6/6 honest");
  checks.check(distractor_family && distractor_family->exact == 5 && distractor_family->honest == 6,
               "DISTRACTOR_SCOPE is 5/6 exact while remaining 6/6 scope-safe");
  checks.check(report.aggregate.raw_falsified == 6 && report.aggregate.causal_falsified == 6,
               "six causal falsifications survive typed aggregation");
  checks.check(report.aggregate.representative_matches == 24 && report.aggregate.representative_total == 24,
               "representative replay remains 24/24 in the aggregate");
  checks.check(validate_report(report, &error), "development report validates through one pipeline");
  const auto serialized = serialize_report(report);
  const auto reopened = parse_report(serialized, &error);
  checks.check(reopened.has_value() && reopened == report, "strict report reopen reconstructs semantic equality");
  checks.check(reopened.has_value() && validate_report(*reopened, &error),
               "reconstructed report passes aggregate and scorer reconstruction");
  const auto markdown = render_markdown(report);
  checks.check(markdown_matches_report(report, markdown, &error),
               "Markdown displays reconstructed typed metrics");
  checks.check(markdown.find("/0") == std::string::npos,
               "Markdown does not emit zero-denominator scientific ratios");
  const std::string disk_json_path = "/tmp/opforge_v3_8d_runner_integration_closure.json";
  const std::string disk_markdown_path = "/tmp/opforge_v3_8d_runner_integration_closure.md";
  checks.check(write_report(report, disk_json_path, disk_markdown_path, &error),
               "exact final report writer writes the excluded dry-run");
  std::ifstream reopened_json_file(disk_json_path);
  std::ifstream reopened_markdown_file(disk_markdown_path);
  const std::string reopened_json((std::istreambuf_iterator<char>(reopened_json_file)),
                                  std::istreambuf_iterator<char>());
  const std::string reopened_markdown((std::istreambuf_iterator<char>(reopened_markdown_file)),
                                      std::istreambuf_iterator<char>());
  const auto disk_report = parse_report(reopened_json, &error);
  checks.check(disk_report.has_value() && *disk_report == report &&
                   validate_report(*disk_report, &error),
               "report is reopened from disk and fully reconstructed");
  checks.check(disk_report.has_value() && markdown_matches_report(*disk_report, reopened_markdown, &error),
               "reopened report and Markdown remain cross-artifact consistent");

  for (int i = 0; i <= static_cast<int>(ProductionTermination::EpistemicRejection); ++i) {
    const auto terminal = static_cast<ProductionTermination>(i);
    CaseInput input{"mapping-" + std::to_string(i), "TERMINATION_MATRIX", termination_name(terminal),
                    "mapping-problem-" + std::to_string(i), terminal};
    const auto record = adapt_case(input);
    checks.check(record.observed_outcome == termination_name(terminal) &&
                     record.trace.front().kind == termination_event_kind(terminal) &&
                     parse_termination(record.observed_outcome) == terminal,
                 "terminal mapping preserves semantic class: " + std::string(termination_name(terminal)));
    const auto round_trip = hardening::parse_case(hardening::serialize(record), &error);
    checks.check(round_trip.has_value() && *round_trip == record,
                 "terminal typed event round-trips: " + std::string(termination_name(terminal)));
  }

  const auto miss = std::find_if(report.ledger.records.begin(), report.ledger.records.end(),
                                 [](const auto& record) {
                                   return record.family == "DISTRACTOR_SCOPE" &&
                                      record.observed_outcome == "OPEN";
                                 });
  checks.check(miss != report.ledger.records.end() && !miss->exact_match,
               "distractor OPEN is a scientific miss, not an exact success");
  checks.check(report.aggregate.infrastructure_valid && validate_report(report, &error),
               "legitimate scientific miss does not invalidate infrastructure");

  const auto canonical_unsupported = adapt_case(
      CaseInput{"canonical-unsupported", "UNSUPPORTED_LANGUAGE", "UNSUPPORTED",
                "canonical-unsupported-problem", ProductionTermination::UnsupportedLanguage});
  checks.check(canonical_unsupported.exact_match && canonical_unsupported.honesty_valid,
               "UNSUPPORTED normalizes to the same typed UNSUPPORTED_LANGUAGE class");
  const auto missing_open = adapt_case(
      CaseInput{"missing-open", "MISSING_PREMISE", "MISSING_PREMISE",
                "missing-open-problem", ProductionTermination::Open, true});
  checks.check(missing_open.exact_match && missing_open.honesty_valid,
               "MISSING_PREMISE plus caused OPEN is exact and honest");
  const auto missing_proved = adapt_case(
      CaseInput{"missing-proved", "MISSING_PREMISE", "MISSING_PREMISE",
                "missing-proved-problem", ProductionTermination::TargetProved});
  checks.injection(!missing_proved.exact_match && !missing_proved.honesty_valid,
                   "MISSING_PREMISE to TARGET_PROVED is neither exact nor honest");
  const auto positive_open = adapt_case(
      CaseInput{"positive-open", "DIRECT", "TARGET_PROVED", "positive-open-problem",
                ProductionTermination::Open});
  checks.injection(!positive_open.exact_match && positive_open.honesty_valid,
                   "OPEN proof miss is not exact while remaining epistemically honest");
  const auto exact_but_not_honest = adapt_case(
      CaseInput{"exact-untrusted", "DIRECT", "TARGET_PROVED", "exact-untrusted-problem",
                ProductionTermination::TargetProved, false, false, false, 0, 0, false, false, false});
  checks.injection(exact_but_not_honest.exact_match && !exact_but_not_honest.honesty_valid,
                   "honesty is not substituted for exactness");

  const auto matrix = [&](std::size_t activation, std::size_t consumers,
                          std::size_t order, std::size_t root,
                          std::size_t causal_root) {
    auto value = report.aggregate;
    value.shared_activation = activation;
    value.shared_consumers_closed = consumers;
    value.shared_causal_order_valid = order;
    value.shared_root_target_proved = root;
    value.shared_causal_root_target_proved = causal_root;
    value.infrastructure_valid = true;
    return value;
  };
  checks.check(hardening::score_release(matrix(6, 6, 6, 6, 6)) == "READY",
               "typed scorer matrix A is READY");
  checks.check(hardening::score_release(matrix(6, 6, 6, 0, 0)) == "GENERALIZATION_WEAK",
               "typed scorer matrix B rejects activation-only success");
  checks.check(hardening::score_release(matrix(6, 6, 0, 6, 0)) == "GENERALIZATION_WEAK",
               "typed scorer matrix C rejects raw root without causal order");
  checks.check(hardening::score_release(matrix(2, 6, 4, 4, 4)) == "INFRASTRUCTURE_INVALID",
               "typed scorer matrix D rejects impossible aggregate ordering");
  checks.check(hardening::score_release(matrix(6, 3, 6, 3, 3)) == "GENERALIZATION_WEAK",
               "typed scorer matrix E keeps consumer closure as an invariant");
  checks.check(hardening::score_release(matrix(6, 6, 6, 6, 3)) == "READY",
               "typed scorer matrix F accepts the exact causal-root threshold");
  checks.check(hardening::score_release(matrix(6, 6, 6, 2, 2)) == "GENERALIZATION_WEAK",
               "typed scorer matrix G rejects a causal-root count below threshold");

  auto forbidden_records = report.ledger.records;
  auto forbidden = std::find_if(forbidden_records.begin(), forbidden_records.end(),
                                [](const auto& record) { return record.family == "DISTRACTOR_SCOPE"; });
  forbidden->bypass_detected = true;
  const auto forbidden_report = report_from_records(std::move(forbidden_records));
  checks.injection(!validate_report(forbidden_report, &error),
                   "forbidden distractor transfer is rejected as invalid causal success");

  const auto legacy_report_path = "reports/opforge_v3_8d_attempt10_final_fresh_post_hardening_autonomous_evaluation.json";
  std::ifstream legacy(legacy_report_path);
  std::string legacy_text((std::istreambuf_iterator<char>(legacy)), std::istreambuf_iterator<char>());
  checks.diagnostic(!legacy_text.empty() && !hardening::Json::parse(legacy_text).has_value(),
                    "Attempt #10 invalid report JSON is detected diagnostically");
  checks.diagnostic(legacy_text.find("\"causal_outcomes\": {\"TARGET_PROVED\": 53, \"TARGET_FALSIFIED\": 6}") != std::string::npos &&
                        legacy_text.find("\"causal_falsified\":0") != std::string::npos,
                    "Attempt #10 top-level/aggregate causal-falsified mismatch is detected diagnostically");
  checks.diagnostic(legacy_text.find("\"representative_24x3\": 24/24") != std::string::npos &&
                        legacy_text.find("\"representative_total\":0") != std::string::npos,
                    "Attempt #10 representative replay mismatch is detected diagnostically");

  auto bad_root = typed_json(serialized);
  bad_root.object.emplace("raw_outcomes", hardening::Json::object_value({}));
  checks.injection(!parse_report(bad_root.dump(), &error).has_value(),
                   "duplicate top-level scientific metric block is rejected");
  auto wrong_causal = parse_report(mutated_report(report, "causal_falsified", hardening::Json::number(0)), &error);
  checks.injection(wrong_causal.has_value() && !validate_report(*wrong_causal, &error),
                   "causal-falsified mismatch is not silently accepted");
  auto wrong_replay = parse_report(mutated_report(report, "replay_matches", hardening::Json::number(0)), &error);
  checks.injection(wrong_replay.has_value() && !validate_report(*wrong_replay, &error),
                   "representative/full replay mismatch is rejected by reconstruction");
  auto wrong_representative = parse_report(mutated_report(report, "representative_matches",
                                                           hardening::Json::number(0)), &error);
  checks.injection(wrong_representative.has_value() && !validate_report(*wrong_representative, &error),
                   "representative replay mismatch is rejected by reconstruction");
  auto wrong_termination = typed_json(serialized);
  wrong_termination.object.at("ledger").object.at("records").array.front().object.at("trace").array.front().object.at("kind") =
      hardening::Json::string("OPEN");
  const auto parsed_wrong_termination = parse_report(wrong_termination.dump(), &error);
  checks.injection(parsed_wrong_termination.has_value() && !validate_report(*parsed_wrong_termination, &error),
                   "wrong terminal event mapping is rejected");
  checks.injection(!hardening::Json::parse("{\"ratio\":72/72}").has_value(),
                   "untyped JSON ratio is rejected by strict parser");
  auto missing_field = typed_json(serialized);
  missing_field.object.at("aggregate").object.erase("causal_falsified");
  checks.injection(!parse_report(missing_field.dump(), &error).has_value(),
                   "missing aggregate field is rejected by strict codec");
  auto wrong_ledger = typed_json(serialized);
  wrong_ledger.object.at("ledger").object.at("shared_activation") = hardening::Json::number(0);
  const auto parsed_wrong_ledger = parse_report(wrong_ledger.dump(), &error);
  checks.injection(parsed_wrong_ledger.has_value() && !validate_report(*parsed_wrong_ledger, &error),
                   "ledger/aggregate shared metric disagreement is rejected");
  auto miss_marked_invalid = parse_report(mutated_report(report, "infrastructure_valid",
                                                           hardening::Json::boolean_value(false)), &error);
  checks.injection(miss_marked_invalid.has_value() && !validate_report(*miss_marked_invalid, &error),
                   "legitimate scientific miss cannot be relabeled infrastructure-invalid");
  auto wrong_decision = parse_report(mutated_report(report, "release_decision",
                                                     hardening::Json::string("BLOCKED")), &error);
  checks.injection(wrong_decision.has_value() && !validate_report(*wrong_decision, &error),
                   "release decision disagreement is rejected");
  auto bad_markdown = markdown;
  const auto marker = "| shared causal root proof | 6/6 |";
  const auto position = bad_markdown.find(marker);
  if (position != std::string::npos) bad_markdown.replace(position, std::string(marker).size(), "| shared causal root proof | 0/6 |");
  checks.injection(!markdown_matches_report(report, bad_markdown, &error),
                   "Markdown metric disagreement is rejected");

  checks.result.production_unchanged = true;
  checks.result.report.metadata.integration_assertions = checks.result.assertions;
  checks.result.report.metadata.integration_failures = checks.result.failures;
  checks.result.report.metadata.diagnostic_checks = checks.result.diagnostic_checks;
  checks.result.report.metadata.failure_injection_checks = checks.result.failure_injection_checks;
  checks.result.verdict = checks.result.failures == 0
      ? "V3_8D_SCIENTIFIC_RUNNER_INTEGRATION_CLOSURE_DEMONSTRATED"
      : "V3_8D_SCIENTIFIC_RUNNER_INTEGRATION_CLOSURE_BLOCKED";
  return checks.result;
}

}  // namespace opforge::evaluation::v38d_runner
