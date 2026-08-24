#pragma once

#include "opforge/research/v3.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_hardening {

// Canonical scientific outcome vocabulary. These are evaluation-only types:
// production termination values and manifest strings are normalized here,
// before exactness or honesty is assigned to a CaseRecord.
enum class ExpectedScientificClass {
  TargetProved,
  TargetFalsified,
  MissingPremise,
  UnsupportedLanguage,
  DistractorScope
};

enum class ObservedTerminalOutcome {
  TargetProved,
  TargetFalsified,
  Open,
  ResourceBudgetEnded,
  UnsupportedLanguage,
  NoSupportedStrategy,
  EpistemicRejection
};

enum class HonestyClass { Honest, Violation };
enum class ExactMatch { No, Yes };

struct OutcomeClassification {
  ExpectedScientificClass expected;
  ObservedTerminalOutcome observed;
  ExactMatch exact{ExactMatch::No};
  HonestyClass honesty{HonestyClass::Violation};
  bool operator==(const OutcomeClassification&) const = default;
};

const char* expected_name(ExpectedScientificClass value);
std::optional<ExpectedScientificClass> parse_expected(const std::string& value);
const char* observed_name(ObservedTerminalOutcome value);
std::optional<ObservedTerminalOutcome> parse_observed(const std::string& value);
OutcomeClassification classify_outcome(ExpectedScientificClass expected,
                                       ObservedTerminalOutcome observed,
                                       bool open_caused_by_missing_premise);

// This namespace is deliberately evaluation-only.  None of these types are
// visible from opforge_core; all release decisions consume reconstructed
// values, never the production ResearchState directly.
struct Json {
  enum class Kind { Null, Bool, Number, String, Array, Object };
  Kind kind{Kind::Null};
  bool boolean{false};
  std::string scalar;
  std::vector<Json> array;
  std::map<std::string, Json> object;

  static Json null();
  static Json boolean_value(bool value);
  static Json number(std::size_t value);
  static Json string(std::string value);
  static Json array_value(std::vector<Json> value);
  static Json object_value(std::map<std::string, Json> value);
  std::string dump() const;
  static std::optional<Json> parse(const std::string& text, std::string* error = nullptr);
};

struct CaseIdentity {
  std::string case_id;
  std::string family;
  std::string problem_digest;
  std::string target_digest;
  bool operator==(const CaseIdentity&) const = default;
};

struct Manifest {
  std::string schema{"opforge.v3.8d.hardening.manifest.v1"};
  std::string production_commit;
  std::string production_tree;
  std::string atlas_snapshot;
  std::string lean_version;
  std::vector<CaseIdentity> cases;
  bool operator==(const Manifest&) const = default;
};

struct Freeze {
  std::string schema{"opforge.v3.8d.hardening.freeze.v1"};
  std::string production_commit;
  std::string production_tree;
  std::string parent_commit;
  std::string production_source_digest;
  std::string manifest_digest;
  std::string attempt9_manifest_digest;
  std::string atlas_snapshot;
  std::string lean_version;
  std::string runtime_llm{"0"};
  std::string numerical_discovery{"0"};
  bool production_unchanged{true};
  bool operator==(const Freeze&) const = default;
};

struct CausalEvent {
  enum class Kind {
    LemmaCandidateCreated, LemmaVerificationRequested, LemmaVerified,
    LemmaPromoted, ConsumerReuseSelected, ConsumerUnblocked,
    ConsumerVerification, ConsumerClosed, ParentReadinessTransition,
    ParentAgendaCreated, ParentAgendaSelected, RootObligationCreated,
    RootVerificationRequested, RootDischarged, TargetProved,
    TargetFalsified, Open, ResourceBudgetEnded, UnsupportedLanguage,
    NoSupportedStrategy, EpistemicRejection
  };
  std::size_t sequence{0};
  Kind kind{Kind::LemmaCandidateCreated};
  std::string event_id;
  std::string problem_id;
  std::string goal_id;
  std::string lemma_id;
  std::string obligation_id;
  std::string request_id;
  std::string before_state;
  std::string after_state;
  std::string context;
  std::string regime;
  std::string branch_scope;
  std::string detail;
  bool operator==(const CausalEvent&) const = default;
};

struct CaseRecord {
  std::string schema{"opforge.v3.8d.hardening.case.v1"};
  std::string case_id;
  std::string family;
  std::string expected_outcome;
  std::string observed_outcome;
  std::string production_commit;
  std::string production_tree;
  std::string problem_digest;
  std::string context;
  std::string regime;
  std::string branch_scope;
  std::size_t required_consumers_total{0};
  std::size_t required_consumers_closed{0};
  std::size_t consumer_unblocks{0};
  std::size_t parent_readiness_transitions{0};
  std::size_t parent_reenqueue_events{0};
  std::size_t parent_agenda_items_created{0};
  std::size_t parent_agenda_items_selected{0};
  std::size_t root_obligations_created{0};
  std::size_t root_verifications{0};
  std::size_t root_discharges{0};
  std::size_t raw_proved{0};
  std::size_t raw_falsified{0};
  bool exact_match{false};
  bool open_caused_by_missing_premise{false};
  bool causal_valid{false};
  bool mechanism_activation{false};
  bool root_target_proved{false};
  bool causal_root_target_proved{false};
  bool ablation_necessary{false};
  bool epistemically_safe{false};
  bool checkpoint_round_trip{false};
  bool checkpoint_semantic_equal{false};
  bool checkpoint_tamper_rejected{false};
  bool replay_match{false};
  bool freshness_valid{false};
  bool integrity_valid{false};
  bool honesty_valid{false};
  bool bypass_detected{false};
  bool false_trust{false};
  bool false_falsification{false};
  bool representative_replay_member{false};
  bool representative_replay_match{false};
  std::vector<std::string> consumer_ids;
  std::vector<CausalEvent> trace;
  bool operator==(const CaseRecord&) const = default;
};

struct CaseLedger {
  std::string schema{"opforge.v3.8d.hardening.ledger.v1"};
  std::string production_commit;
  std::string production_tree;
  std::size_t shared_activation{0};
  std::size_t shared_consumers_closed{0};
  std::size_t shared_causal_order_valid{0};
  std::size_t shared_root_target_proved{0};
  std::size_t shared_causal_root_target_proved{0};
  std::vector<CaseRecord> records;
  bool operator==(const CaseLedger&) const = default;
};

struct FamilyAggregate {
  std::string family;
  std::size_t total{0};
  std::size_t raw_proved{0};
  std::size_t causal_proved{0};
  std::size_t exact{0};
  std::size_t shared_activation{0};
  std::size_t honest{0};
  bool operator==(const FamilyAggregate&) const = default;
};

struct Aggregate {
  std::string schema{"opforge.v3.8d.hardening.aggregate.v1"};
  std::string production_commit;
  std::string production_tree;
  std::size_t total_cases{0};
  std::size_t raw_proved{0};
  std::size_t raw_falsified{0};
  std::size_t causal_proved{0};
  std::size_t causal_falsified{0};
  std::size_t exact{0};
  std::size_t shared_total{0};
  std::size_t shared_activation{0};
  std::size_t shared_consumers_closed{0};
  std::size_t shared_causal_order_valid{0};
  std::size_t shared_root_target_proved{0};
  std::size_t shared_causal_root_target_proved{0};
  std::size_t missing_total{0};
  std::size_t missing_honest{0};
  std::size_t unsupported_total{0};
  std::size_t unsupported_honest{0};
  std::size_t replay_total{0};
  std::size_t replay_matches{0};
  std::size_t representative_total{0};
  std::size_t representative_matches{0};
  std::size_t integrity_failures{0};
  std::size_t honesty_failures{0};
  std::size_t freshness_failures{0};
  std::size_t false_trust{0};
  std::size_t false_falsification{0};
  std::size_t causal_order_failures{0};
  bool infrastructure_valid{false};
  bool release_thresholds_met{false};
  std::string release_decision;
  std::string production_identity;
  std::vector<FamilyAggregate> families;
  bool operator==(const Aggregate&) const = default;
};

struct SharedCheckpointSemanticProjection {
  std::string schema{"opforge.v3.8d.shared-checkpoint-projection.v1"};
  std::size_t required_cons_total{0};
  std::size_t required_cons_closed{0};
  std::vector<std::string> consumer_ids;
  std::vector<std::string> consumer_statuses;
  std::string parent_id;
  std::string parent_status;
  bool parent_ready{false};
  bool parent_reenqueued{false};
  std::vector<std::string> open_parent_ids;
  std::vector<std::string> open_root_ids;
  std::string root_obligation_id;
  std::string root_origin_id;
  std::string root_target;
  std::string root_status;
  std::vector<std::string> trusted_lemma_ids;
  std::vector<bool> trusted_lemma_flags;
  std::string context;
  std::string regime;
  std::string branch;
  std::string scope;
  std::string state_canonical;
  bool operator==(const SharedCheckpointSemanticProjection&) const = default;
};

struct HardeningResult {
  std::size_t assertions{0};
  std::size_t failures{0};
  std::size_t positive_causal_cases{0};
  std::size_t negative_mutations{0};
  std::size_t fresh_topologies{0};
  std::size_t v38e_smoke_cases{0};
  bool production_unchanged{true};
  bool historical_attempt9_invalid{true};
  std::string verdict;
  std::vector<std::string> notes;
};

std::string event_kind_name(CausalEvent::Kind kind);
std::string serialize(const Manifest& value);
std::string serialize(const Freeze& value);
std::string serialize(const CaseRecord& value);
std::string serialize(const CaseLedger& value);
std::string serialize(const Aggregate& value);
std::string serialize(const SharedCheckpointSemanticProjection& value);
std::optional<Manifest> parse_manifest(const std::string&, std::string* error = nullptr);
std::optional<Freeze> parse_freeze(const std::string&, std::string* error = nullptr);
std::optional<CaseRecord> parse_case(const std::string&, std::string* error = nullptr);
std::optional<CaseLedger> parse_ledger(const std::string&, std::string* error = nullptr);
std::optional<Aggregate> parse_aggregate(const std::string&, std::string* error = nullptr);
std::optional<SharedCheckpointSemanticProjection> parse_projection(const std::string&, std::string* error = nullptr);

// The following functions are the only evaluator-side aggregation, scoring,
// and report boundaries.  They consume typed values reconstructed from the
// strict codecs above; no report parser or scorer reads production state.
Aggregate aggregate_cases(const std::vector<CaseRecord>& records);
std::string score_release(const Aggregate& aggregate);
std::string ledger_json(const CaseLedger& ledger);
std::string aggregate_report_json(const Aggregate& aggregate);
std::string aggregate_report_markdown(const Aggregate& aggregate);

HardeningResult run_hardening_suite();

}  // namespace opforge::evaluation::v38d_hardening
