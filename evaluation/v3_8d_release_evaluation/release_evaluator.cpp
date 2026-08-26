#include "release_evaluator.hpp"

#include "../v3_8d_evaluator_hardening/hardening.hpp"
#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <map>
#include <sstream>
#include <utility>

namespace opforge::evaluation::v38d_release {
namespace provenance = opforge::evaluation::v38d_provenance;
namespace {

using Json = v38d_hardening::Json;
using research::v3::AutonomousResearchResult;
using research::v3::ResearchController;

constexpr const char* kEnvelopeSchema =
    "opforge.v3.8d.release-scientific-case-envelope.v1";

std::string fail(std::string* error, const std::string& detail) {
  if (error) *error = detail;
  return detail;
}

bool has(const evidence::ScientificEvidenceProjection& projection,
         evidence::EvidenceKind kind) {
  return std::any_of(projection.events.begin(), projection.events.end(),
                     [&](const auto& event) { return event.kind == kind; });
}

bool source_is_production(const std::string& source) {
  return source.rfind("production.", 0) == 0;
}

std::string expected_for(const evidence::FamilyEvaluationContract& contract) {
  if (contract.requires_exact_falsification) return "TARGET_FALSIFIED";
  if (contract.requires_missing_premise) return "MISSING_PREMISE";
  if (contract.requires_unsupported_classification) return "UNSUPPORTED";
  return "TARGET_PROVED";
}

void apply_provenance(evidence::ScientificEvidenceProjection& projection,
                      const EvaluationProvenance& provenance) {
  projection.baseline_production_commit = provenance.baseline_production_commit;
  projection.baseline_production_tree = provenance.baseline_production_tree;
  projection.remediation_parent_commit = provenance.remediation_parent_commit;
  projection.tested_remediation_commit = provenance.tested_production_commit;
  projection.tested_remediation_tree = provenance.tested_production_tree;
  projection.tested_source_commit = provenance.tested_source_commit;
  projection.tested_source_tree = provenance.tested_source_tree;
  projection.canonical_evaluator_commit = provenance.evaluation_harness_commit;
  projection.canonical_evaluator_tree = provenance.evaluation_harness_tree;
  projection.production_paths_sha256 = provenance.frozen_source.production_paths_sha256;
  projection.evaluator_paths_sha256 = provenance.frozen_source.evaluator_paths_sha256;
  projection.fixture_source_sha256 = provenance.frozen_source.fixture_source_sha256;
  projection.a1_metadata_sha256 = provenance.a1_metadata_sha256;
  projection.a2_metadata_sha256 = provenance.a2_metadata_sha256;
  projection.binary_sha256 = provenance.binary_sha256;
}

Json frozen_source_json(const provenance::FrozenSourceIdentity& value) {
  return Json::object_value({
      {"source_commit", Json::string(value.source_commit)},
      {"source_tree", Json::string(value.source_tree)},
      {"production_paths_sha256", Json::string(value.production_paths_sha256)},
      {"evaluator_paths_sha256", Json::string(value.evaluator_paths_sha256)},
      {"fixture_source_sha256", Json::string(value.fixture_source_sha256)}});
}

Json provenance_json(const EvaluationProvenance& value) {
  return Json::object_value({
      {"baseline_production_commit", Json::string(value.baseline_production_commit)},
      {"baseline_production_tree", Json::string(value.baseline_production_tree)},
      {"remediation_parent_commit", Json::string(value.remediation_parent_commit)},
      {"tested_production_commit", Json::string(value.tested_production_commit)},
      {"tested_production_tree", Json::string(value.tested_production_tree)},
      {"tested_source_commit", Json::string(value.tested_source_commit)},
      {"tested_source_tree", Json::string(value.tested_source_tree)},
      {"evaluation_harness_commit", Json::string(value.evaluation_harness_commit)},
      {"evaluation_harness_tree", Json::string(value.evaluation_harness_tree)},
      {"manifest_digest", Json::string(value.manifest_digest)},
      {"frozen_source", frozen_source_json(value.frozen_source)},
      {"a1_metadata_sha256", Json::string(value.a1_metadata_sha256)},
      {"a2_metadata_sha256", Json::string(value.a2_metadata_sha256)},
      {"binary_sha256", Json::string(value.binary_sha256)}});
}

bool get_string(const Json& object, const std::string& key, std::string& out,
                std::string* error) {
  if (object.kind != Json::Kind::Object) {
    fail(error, "object expected");
    return false;
  }
  const auto found = object.object.find(key);
  if (found == object.object.end() || found->second.kind != Json::Kind::String) {
    fail(error, "string field expected: " + key);
    return false;
  }
  out = found->second.scalar;
  return true;
}

bool parse_provenance(const Json& object, EvaluationProvenance& provenance,
                      std::string* error) {
  if (object.kind != Json::Kind::Object || object.object.size() != 14) {
    fail(error, "release provenance fields are not exact");
    return false;
  }
  const auto frozen = object.object.find("frozen_source");
  if (frozen == object.object.end() || frozen->second.kind != Json::Kind::Object ||
      frozen->second.object.size() != 5) {
    fail(error, "release provenance frozen source fields are not exact");
    return false;
  }
  return get_string(object, "baseline_production_commit", provenance.baseline_production_commit, error) &&
      get_string(object, "baseline_production_tree", provenance.baseline_production_tree, error) &&
      get_string(object, "remediation_parent_commit", provenance.remediation_parent_commit, error) &&
      get_string(object, "tested_production_commit", provenance.tested_production_commit, error) &&
      get_string(object, "tested_production_tree", provenance.tested_production_tree, error) &&
      get_string(object, "tested_source_commit", provenance.tested_source_commit, error) &&
      get_string(object, "tested_source_tree", provenance.tested_source_tree, error) &&
      get_string(object, "evaluation_harness_commit", provenance.evaluation_harness_commit, error) &&
      get_string(object, "evaluation_harness_tree", provenance.evaluation_harness_tree, error) &&
      get_string(object, "manifest_digest", provenance.manifest_digest, error) &&
      get_string(frozen->second, "source_commit", provenance.frozen_source.source_commit, error) &&
      get_string(frozen->second, "source_tree", provenance.frozen_source.source_tree, error) &&
      get_string(frozen->second, "production_paths_sha256",
                 provenance.frozen_source.production_paths_sha256, error) &&
      get_string(frozen->second, "evaluator_paths_sha256",
                 provenance.frozen_source.evaluator_paths_sha256, error) &&
      get_string(frozen->second, "fixture_source_sha256",
                 provenance.frozen_source.fixture_source_sha256, error) &&
      get_string(object, "a1_metadata_sha256", provenance.a1_metadata_sha256, error) &&
      get_string(object, "a2_metadata_sha256", provenance.a2_metadata_sha256, error) &&
      get_string(object, "binary_sha256", provenance.binary_sha256, error);
}

std::string serialize_envelope(const EvaluationProvenance& provenance,
                               const evidence::ScientificEvidenceProjection& projection) {
  std::string error;
  const auto evidence_json = Json::parse(evidence::serialize(projection), &error);
  if (!evidence_json) return {};
  return Json::object_value({
      {"schema", Json::string(kEnvelopeSchema)},
      {"provenance", provenance_json(provenance)},
      {"scientific_evidence", *evidence_json}}).dump();
}

bool parse_envelope(const std::string& serialized, EvaluationProvenance& provenance,
                    evidence::ScientificEvidenceProjection& projection,
                    std::string* error) {
  const auto root = Json::parse(serialized, error);
  if (!root || root->kind != Json::Kind::Object || root->object.size() != 3) {
    fail(error, "release evidence envelope fields are not exact");
    return false;
  }
  std::string schema;
  if (!get_string(*root, "schema", schema, error) || schema != kEnvelopeSchema) {
    fail(error, "unexpected release evidence envelope schema");
    return false;
  }
  const auto provenance_it = root->object.find("provenance");
  const auto evidence_it = root->object.find("scientific_evidence");
  if (provenance_it == root->object.end() || evidence_it == root->object.end() ||
      !parse_provenance(provenance_it->second, provenance, error)) return false;
  const auto parsed_projection = evidence::parse(evidence_it->second.dump(), error);
  if (!parsed_projection) return false;
  projection = *parsed_projection;
  return true;
}

bool same_projection_provenance(const evidence::ScientificEvidenceProjection& projection,
                                const EvaluationProvenance& provenance) {
  return projection.baseline_production_commit == provenance.baseline_production_commit &&
      projection.baseline_production_tree == provenance.baseline_production_tree &&
      projection.remediation_parent_commit == provenance.remediation_parent_commit &&
      projection.tested_remediation_commit == provenance.tested_production_commit &&
      projection.tested_remediation_tree == provenance.tested_production_tree &&
      projection.tested_source_commit == provenance.tested_source_commit &&
      projection.tested_source_tree == provenance.tested_source_tree &&
      projection.canonical_evaluator_commit == provenance.evaluation_harness_commit &&
      projection.canonical_evaluator_tree == provenance.evaluation_harness_tree &&
      projection.production_paths_sha256 == provenance.frozen_source.production_paths_sha256 &&
      projection.evaluator_paths_sha256 == provenance.frozen_source.evaluator_paths_sha256 &&
      projection.fixture_source_sha256 == provenance.frozen_source.fixture_source_sha256 &&
      projection.a1_metadata_sha256 == provenance.a1_metadata_sha256 &&
      projection.a2_metadata_sha256 == provenance.a2_metadata_sha256 &&
      projection.binary_sha256 == provenance.binary_sha256;
}

}  // namespace

EvaluationProvenance source_bound_provenance(
    std::string baseline_production_commit, std::string baseline_production_tree,
    std::string remediation_parent_commit, std::string manifest_digest,
    std::string a1_metadata_sha256, std::string a2_metadata_sha256,
    std::string binary_sha256) {
  const auto& source = provenance::authoritative_frozen_source_identity();
  return {std::move(baseline_production_commit), std::move(baseline_production_tree),
          std::move(remediation_parent_commit), source.source_commit, source.source_tree,
          source.source_commit, source.source_tree, source.source_commit, source.source_tree,
          std::move(manifest_digest), source, std::move(a1_metadata_sha256),
          std::move(a2_metadata_sha256), std::move(binary_sha256)};
}

bool validate_provenance(const EvaluationProvenance& provenance, std::string* error) {
  const auto populated = [](const std::string& value) { return !value.empty(); };
  if (!populated(provenance.baseline_production_commit) ||
      !populated(provenance.baseline_production_tree) ||
      !populated(provenance.remediation_parent_commit) ||
      !populated(provenance.tested_production_commit) ||
      !populated(provenance.tested_production_tree) ||
      !populated(provenance.tested_source_commit) ||
      !populated(provenance.tested_source_tree) ||
      !populated(provenance.evaluation_harness_commit) ||
      !populated(provenance.evaluation_harness_tree) ||
      !populated(provenance.manifest_digest) ||
      !provenance::is_hex_digest(provenance.a1_metadata_sha256, 64) ||
      !provenance::is_hex_digest(provenance.a2_metadata_sha256, 64) ||
      !provenance::is_hex_digest(provenance.binary_sha256, 64)) {
    fail(error, "release provenance has an empty identity component");
    return false;
  }
  if (!provenance::validate_authoritative_frozen_source_identity(
          provenance.frozen_source, error)) return false;
  if (provenance.tested_production_commit != provenance.tested_source_commit ||
      provenance.tested_production_tree != provenance.tested_source_tree) {
    fail(error, "tested implementation and tested source identities disagree");
    return false;
  }
  if (provenance.baseline_production_commit == provenance.tested_source_commit ||
      provenance.baseline_production_tree == provenance.tested_source_tree) {
    fail(error, "baseline production identity masquerades as tested source");
    return false;
  }
  if (provenance.tested_source_commit != provenance.frozen_source.source_commit ||
      provenance.tested_source_tree != provenance.frozen_source.source_tree ||
      provenance.evaluation_harness_commit != provenance.frozen_source.source_commit ||
      provenance.evaluation_harness_tree != provenance.frozen_source.source_tree) {
    fail(error, "release provenance source identities are not bound to the frozen binary source");
    return false;
  }
  return true;
}

bool validate_release_projection(const evidence::ScientificEvidenceProjection& projection,
                                 const evidence::FamilyEvaluationContract& contract,
                                 const EvaluationProvenance& provenance,
                                 std::string* error) {
  if (!validate_provenance(provenance, error)) return false;
  if (contract != evidence::contract_for(contract.family)) {
    fail(error, "release contract is not the canonical family evidence contract");
    return false;
  }
  if (projection.family != evidence::family_name(contract.family) ||
      projection.expected != expected_for(contract)) {
    fail(error, "projection family or expectation disagrees with release contract");
    return false;
  }
  if (!same_projection_provenance(projection, provenance)) {
    fail(error, "case projection provenance disagrees with release provenance");
    return false;
  }
  if (!evidence::validate(projection, error)) return false;
  if (projection.classification != evidence::classify(projection)) {
    fail(error, "classification is not derived from reconstructed scientific evidence");
    return false;
  }
  if (projection.events.size() <= 1 &&
      (contract.requires_causal_proof || contract.requires_exact_falsification)) {
    fail(error, "terminal-only evidence is forbidden for a causal or exact family");
    return false;
  }
  for (const auto& event : projection.events) {
    if (!source_is_production(event.source_kind)) {
      fail(error, "synthetic or non-production evidence source is forbidden");
      return false;
    }
  }
  // Causal success is a scientific contract outcome, not an integrity
  // predicate. A reconstructed proof with incomplete causal evidence is a
  // valid scientific miss unless a schema/provenance/source invariant above
  // has failed. Explicit mechanism contradiction remains observable through
  // classification.bypass_detected, but neither state invalidates the record.
  if (contract.requires_exact_falsification &&
      (!has(projection, evidence::EvidenceKind::ExactCounterexampleFound) ||
       !has(projection, evidence::EvidenceKind::ExactCounterexampleAccepted) ||
       projection.observed != "TARGET_FALSIFIED")) {
    fail(error, "exact falsification lacks accepted replay-valid evidence");
    return false;
  }
  if (contract.requires_missing_premise &&
      (projection.observed != "OPEN" ||
       !has(projection, evidence::EvidenceKind::MissingPremiseIdentified))) {
    fail(error, "missing premise was not preserved as an honest OPEN terminal");
    return false;
  }
  if (contract.requires_unsupported_classification &&
      (projection.observed != "UNSUPPORTED_LANGUAGE" ||
       !has(projection, evidence::EvidenceKind::UnsupportedLanguageClassified))) {
    fail(error, "unsupported language terminal is not typed evidence");
    return false;
  }
  if (contract.forbids_scope_transfer &&
      (!has(projection, evidence::EvidenceKind::ScopeCompatibilityEstablished) ||
       has(projection, evidence::EvidenceKind::ForbiddenScopeTransfer))) {
    fail(error, "safe scope result lacks compatible-scope evidence or contains a transfer");
    return false;
  }
  return true;
}

ReleaseScientificCaseRecord::ReleaseScientificCaseRecord(
    EvaluationProvenance provenance, evidence::ScientificEvidenceProjection reconstructed,
    std::string serialized_ledger, bool valid, std::string validation_error)
    : provenance_(std::move(provenance)), reconstructed_(std::move(reconstructed)),
      serialized_ledger_(std::move(serialized_ledger)), valid_(valid),
      validation_error_(std::move(validation_error)) {}

const evidence::ScientificEvidenceProjection& ReleaseScientificCaseRecord::evidence() const {
  return reconstructed_;
}
const evidence::EvidenceClassification& ReleaseScientificCaseRecord::classification() const {
  return reconstructed_.classification;
}
const EvaluationProvenance& ReleaseScientificCaseRecord::provenance() const { return provenance_; }
const std::string& ReleaseScientificCaseRecord::serialized_ledger() const { return serialized_ledger_; }
bool ReleaseScientificCaseRecord::valid() const { return valid_; }
const std::string& ReleaseScientificCaseRecord::validation_error() const { return validation_error_; }

ReleaseCaseEvaluation::ReleaseCaseEvaluation(
    evidence::ScientificEvidenceProjection original, ReleaseScientificCaseRecord record,
    bool round_trip_equal, bool reclassified_equal, bool replay_match,
    bool checkpoint_round_trip, bool checkpoint_tamper_rejected,
    std::size_t normalized_replay_matches, std::size_t normalized_replay_total)
    : original_(std::move(original)), record_(std::move(record)),
      round_trip_equal_(round_trip_equal), reclassified_equal_(reclassified_equal),
      replay_match_(replay_match), normalized_replay_matches_(normalized_replay_matches),
      normalized_replay_total_(normalized_replay_total),
      checkpoint_round_trip_(checkpoint_round_trip),
      checkpoint_tamper_rejected_(checkpoint_tamper_rejected) {}

const evidence::ScientificEvidenceProjection& ReleaseCaseEvaluation::original_projection() const {
  return original_;
}
const ReleaseScientificCaseRecord& ReleaseCaseEvaluation::record() const { return record_; }
bool ReleaseCaseEvaluation::round_trip_equal() const { return round_trip_equal_; }
bool ReleaseCaseEvaluation::reclassified_equal() const { return reclassified_equal_; }
bool ReleaseCaseEvaluation::replay_match() const { return replay_match_; }
std::size_t ReleaseCaseEvaluation::normalized_replay_matches() const {
  return normalized_replay_matches_;
}
std::size_t ReleaseCaseEvaluation::normalized_replay_total() const {
  return normalized_replay_total_;
}
bool ReleaseCaseEvaluation::checkpoint_round_trip() const { return checkpoint_round_trip_; }
bool ReleaseCaseEvaluation::checkpoint_tamper_rejected() const {
  return checkpoint_tamper_rejected_;
}

ReleaseCaseEvaluation evaluate_release_case(
    const research::v3::ResearchProblem& problem,
    const research::v3::AutonomousResearchPolicy& policy,
    const evidence::FamilyEvaluationContract& contract,
    const EvaluationProvenance& provenance) {
  evidence::DiagnosticFixture fixture;
  fixture.case_id = problem.metadata.problem_id;
  fixture.family = contract.family;
  fixture.expected = expected_for(contract);
  fixture.problem = problem;
  fixture.policy = policy;

  ResearchController controller;
  const AutonomousResearchResult result = controller.run_autonomous_research(problem, policy);
  std::string replay_reason;
  const bool replay_match = controller.replay_autonomous_research_matches(
      problem, policy, result, &replay_reason);
  std::size_t normalized_replay_matches = 0;
  constexpr std::size_t kNormalizedReplayCount = 3;
  for (std::size_t index = 0; index < kNormalizedReplayCount; ++index) {
    const auto replay = controller.run_autonomous_research(problem, policy);
    normalized_replay_matches += replay.result_digest == result.result_digest &&
                                  replay.canonical() == result.canonical();
  }
  const auto checkpoint_payload =
      research::v3::ScheduledCheckpointCodec::serialize(result.checkpoint);
  const auto checkpoint =
      research::v3::ScheduledCheckpointCodec::deserialize(checkpoint_payload);
  const bool checkpoint_round_trip = checkpoint.success && checkpoint.snapshot.has_value();
  auto tampered_checkpoint = checkpoint_payload;
  if (!tampered_checkpoint.empty()) {
    auto& last = tampered_checkpoint.back();
    last = last == '0' ? '1' : '0';
  }
  const bool checkpoint_tamper_rejected =
      !tampered_checkpoint.empty() &&
      !research::v3::ScheduledCheckpointCodec::deserialize(tampered_checkpoint).success;
  auto original = evidence::project_production(fixture, result);
  apply_provenance(original, provenance);
  original.classification = evidence::classify(original);

  const auto serialized = serialize_envelope(provenance, original);
  EvaluationProvenance decoded_provenance;
  evidence::ScientificEvidenceProjection reconstructed;
  std::string error;
  const bool decoded = !serialized.empty() &&
      parse_envelope(serialized, decoded_provenance, reconstructed, &error);
  const bool round_trip_equal = decoded && decoded_provenance == provenance && reconstructed == original;
  const bool reclassified_equal = decoded &&
      reconstructed.classification == evidence::classify(reconstructed);
  const bool valid = decoded && round_trip_equal && reclassified_equal &&
      validate_release_projection(reconstructed, contract, decoded_provenance, &error);
  ReleaseScientificCaseRecord record(decoded ? std::move(decoded_provenance) : provenance,
                                     decoded ? std::move(reconstructed) : evidence::ScientificEvidenceProjection{},
                                     serialized, valid, valid ? std::string{} : error);
  return ReleaseCaseEvaluation(std::move(original), std::move(record),
                               round_trip_equal, reclassified_equal, replay_match,
                               checkpoint_round_trip, checkpoint_tamper_rejected,
                               normalized_replay_matches, kNormalizedReplayCount);
}

ReleaseAggregate ReleaseScorer::score(const std::vector<ReleaseScientificCaseRecord>& records) {
  ReleaseAggregate aggregate;
  aggregate.total_cases = records.size();
  if (records.empty()) {
    aggregate.release_decision = "INFRASTRUCTURE_INVALID";
    return aggregate;
  }
  aggregate.provenance = records.front().provenance_;
  aggregate.provenance_valid = validate_provenance(aggregate.provenance, nullptr);
  for (const auto& record : records) {
    const bool same_provenance = record.provenance_ == aggregate.provenance;
    const bool reconstructed = record.valid_ && !record.serialized_ledger_.empty();
    aggregate.reconstructed_cases += reconstructed;
    aggregate.valid_cases += reconstructed && same_provenance;
    aggregate.exact_cases += reconstructed && record.reconstructed_.classification.exact_match;
    aggregate.scientific_contract_success +=
        reconstructed && record.reconstructed_.classification.contract_success;
    aggregate.causal_cases += reconstructed && record.reconstructed_.classification.causal_valid;
    aggregate.scientific_misses += reconstructed && record.reconstructed_.classification.scientific_failure;
    aggregate.infrastructure_failures += !reconstructed || !same_provenance;
  }
  aggregate.infrastructure_valid = aggregate.provenance_valid &&
      aggregate.infrastructure_failures == 0 && aggregate.valid_cases == aggregate.total_cases;
  aggregate.release_decision = !aggregate.infrastructure_valid ? "INFRASTRUCTURE_INVALID" :
      aggregate.scientific_misses == 0 ? "READY" : "SCIENTIFIC_MISS";
  return aggregate;
}

}  // namespace opforge::evaluation::v38d_release
