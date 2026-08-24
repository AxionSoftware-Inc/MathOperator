#pragma once

#include "../v3_8d_evaluator_hardening/hardening.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_runner {

namespace hardening = v38d_hardening;

using ExpectedScientificClass = hardening::ExpectedScientificClass;
using ObservedTerminalOutcome = hardening::ObservedTerminalOutcome;
using HonestyClass = hardening::HonestyClass;
using ExactMatch = hardening::ExactMatch;
using OutcomeClassification = hardening::OutcomeClassification;

// This is the only runner-side representation of a production terminal
// result.  The adapter below is the sole boundary that turns it into the
// evaluator's typed CaseRecord.
using ProductionTermination = ObservedTerminalOutcome;

struct CaseInput {
  std::string case_id;
  std::string family;
  std::string expected_outcome;
  std::string problem_digest;
  ProductionTermination observed{ProductionTermination::Open};
  bool open_caused_by_missing_premise{false};
  bool causal_valid{true};
  bool mechanism_activation{false};
  std::size_t required_consumers_total{0};
  std::size_t required_consumers_closed{0};
  bool root_target_proved{false};
  bool causal_root_target_proved{false};
  bool honesty_valid{true};
  bool integrity_valid{true};
  bool representative_replay_member{false};
  bool representative_replay_match{false};
};

struct ClosureMetadata {
  std::string schema{"opforge.v3.8d.scientific-runner.closure-metadata.v1"};
  std::string frozen_production_commit;
  std::string frozen_production_tree;
  std::string runner_integration_closure_commit{"UNCOMMITTED"};
  std::string runner_integration_closure_tree{"UNCOMMITTED"};
  std::size_t integration_assertions{0};
  std::size_t integration_failures{0};
  std::size_t diagnostic_checks{0};
  std::size_t failure_injection_checks{0};
  std::string debug_ctest{"NOT_RUN"};
  std::string release_ctest{"NOT_RUN"};
  std::string asan_ubsan_ctest{"NOT_RUN"};
  std::string lean_gate{"NOT_RUN"};
  std::string git_diff_check{"NOT_RUN"};
  bool no_attempt11{true};
  bool no_v39{true};
  bool operator==(const ClosureMetadata&) const = default;
};

struct RunnerReport {
  std::string schema{"opforge.v3.8d.scientific-runner.report.v1"};
  hardening::CaseLedger ledger;
  hardening::Aggregate aggregate;
  ClosureMetadata metadata;
  bool operator==(const RunnerReport&) const = default;
};

struct IntegrationResult {
  std::size_t assertions{0};
  std::size_t failures{0};
  std::size_t diagnostic_checks{0};
  std::size_t failure_injection_checks{0};
  bool production_unchanged{true};
  std::string verdict;
  RunnerReport report;
  std::string last_failure;
  std::vector<std::string> failure_details;
};

const char* termination_name(ProductionTermination value);
std::optional<ProductionTermination> parse_termination(const std::string& value);
hardening::CausalEvent::Kind termination_event_kind(ProductionTermination value);
std::optional<ExpectedScientificClass> parse_expected(const std::string& value);

hardening::CaseRecord adapt_case(const CaseInput& input);
hardening::CaseLedger development_ledger();
RunnerReport development_report();

std::string serialize_report(const RunnerReport& report);
std::optional<RunnerReport> parse_report(const std::string& text,
                                         std::string* error = nullptr);
bool validate_report(const RunnerReport& report, std::string* error = nullptr);
bool markdown_matches_report(const RunnerReport& report, const std::string& markdown,
                             std::string* error = nullptr);
std::string render_markdown(const RunnerReport& report);
bool write_report(const RunnerReport& report, const std::string& json_path,
                  const std::string& markdown_path, std::string* error = nullptr);

IntegrationResult run_integration_suite();

}  // namespace opforge::evaluation::v38d_runner
