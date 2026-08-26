#include "../evaluation/v3_8d_release_evaluation/future_attempt_template.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <type_traits>

namespace {

namespace release = opforge::evaluation::v38d_release;
namespace evidence = opforge::evaluation::v38d_evidence;
namespace research = opforge::research::v3;

static_assert(!std::is_default_constructible_v<release::ReleaseScientificCaseRecord>);
static_assert(!std::is_constructible_v<release::ReleaseScientificCaseRecord,
                                      release::DevelopmentCaseRecord>);
static_assert(!std::is_invocable_v<decltype(&release::ReleaseScorer::score),
                                   std::vector<release::DevelopmentCaseRecord>>);

release::EvaluationProvenance provenance() {
  return release::source_bound_provenance(
      "e4856eecc05686004c2dfa7395bc032300a40ac2",
      "0fb80e0984c24ac51b693b2fa3966d4264062afd",
      "release-path-singularity-remediation-parent",
      "release-path-singularity-development-manifest", std::string(64, 'a'),
      std::string(64, 'b'), std::string(64, 'c'));
}

std::string expected(const evidence::FamilyEvaluationContract& contract) {
  if (contract.requires_exact_falsification) return "TARGET_FALSIFIED";
  if (contract.requires_missing_premise) return "MISSING_PREMISE";
  if (contract.requires_unsupported_classification) return "UNSUPPORTED";
  return "TARGET_PROVED";
}

void apply_provenance(evidence::ScientificEvidenceProjection& projection,
                      const release::EvaluationProvenance& value) {
  projection.baseline_production_commit = value.baseline_production_commit;
  projection.baseline_production_tree = value.baseline_production_tree;
  projection.remediation_parent_commit = value.remediation_parent_commit;
  projection.tested_remediation_commit = value.tested_production_commit;
  projection.tested_remediation_tree = value.tested_production_tree;
  projection.tested_source_commit = value.tested_source_commit;
  projection.tested_source_tree = value.tested_source_tree;
  projection.canonical_evaluator_commit = value.evaluation_harness_commit;
  projection.canonical_evaluator_tree = value.evaluation_harness_tree;
  projection.production_paths_sha256 = value.frozen_source.production_paths_sha256;
  projection.evaluator_paths_sha256 = value.frozen_source.evaluator_paths_sha256;
  projection.fixture_source_sha256 = value.frozen_source.fixture_source_sha256;
  projection.a1_metadata_sha256 = value.a1_metadata_sha256;
  projection.a2_metadata_sha256 = value.a2_metadata_sha256;
  projection.binary_sha256 = value.binary_sha256;
}

evidence::ScientificEvidenceProjection projected(const evidence::DiagnosticFixture& fixture,
                                                  const release::EvaluationProvenance& value) {
  research::ResearchController controller;
  const auto result = controller.run_autonomous_research(fixture.problem, fixture.policy);
  auto projection = evidence::project_production(fixture, result);
  apply_provenance(projection, value);
  projection.classification = evidence::classify(projection);
  return projection;
}

bool has(const evidence::ScientificEvidenceProjection& value, evidence::EvidenceKind kind) {
  return std::any_of(value.events.begin(), value.events.end(),
                     [&](const auto& event) { return event.kind == kind; });
}

const evidence::DiagnosticFixture& fixture_for(
    const std::vector<evidence::DiagnosticFixture>& fixtures, evidence::DiagnosticFamily family) {
  return *std::find_if(fixtures.begin(), fixtures.end(), [&](const auto& fixture) {
    return fixture.family == family;
  });
}

}  // namespace

int main() {
  std::size_t assertions = 0;
  std::size_t failures = 0;
  const auto check = [&](bool condition, const std::string& message) {
    ++assertions;
    if (!condition) {
      ++failures;
      std::cerr << "FAIL: " << message << '\n';
    }
  };

  const auto identity = provenance();
  check(release::validate_provenance(identity), "split release provenance is accepted");
  auto ambiguous = identity;
  ambiguous.tested_source_commit = ambiguous.baseline_production_commit;
  check(!release::validate_provenance(ambiguous),
        "baseline identity cannot substitute for tested source identity");
  auto stale_production = identity;
  stale_production.tested_production_commit = "6e1cac0d9d1b05d3f95ed3b7ce2f932360787574";
  stale_production.tested_source_commit = stale_production.tested_production_commit;
  check(!release::validate_provenance(stale_production),
        "stale production identity cannot enter a source-bound release envelope");
  auto stale_evaluator = identity;
  stale_evaluator.evaluation_harness_commit = "8933af6b399da80e3b7ec4ec56e8b444fa4034ba";
  check(!release::validate_provenance(stale_evaluator),
        "stale evaluator identity cannot enter a source-bound release envelope");
  auto mutated_production_paths = identity;
  mutated_production_paths.frozen_source.production_paths_sha256 = std::string(64, '0');
  check(!release::validate_provenance(mutated_production_paths),
        "production path mutation after freeze invalidates release provenance");
  auto mutated_evaluator_paths = identity;
  mutated_evaluator_paths.frozen_source.evaluator_paths_sha256 = std::string(64, '0');
  check(!release::validate_provenance(mutated_evaluator_paths),
        "evaluator path mutation after freeze invalidates release provenance");

  const auto fixtures = evidence::build_excluded_fixtures();
  check(fixtures.size() == 13, "development matrix has all 13 family fixtures");
  std::vector<release::FutureAttemptCase> matrix;
  matrix.reserve(fixtures.size());
  for (const auto& fixture : fixtures) {
    matrix.push_back({fixture.problem, fixture.policy, evidence::contract_for(fixture.family), identity});
  }
  const auto report = release::run_future_attempt_template(matrix);
  check(report.cases.size() == 13, "future template evaluated every development family through the public path");
  check(report.aggregate.total_cases == 13,
        "release aggregate consumed only future-template reconstructed records");
  for (const auto& item : report.cases) {
    check(!item.record().serialized_ledger().empty(), "each release case serializes its evidence envelope");
    check(item.round_trip_equal() == item.reclassified_equal() || !item.record().valid(),
          "a release record cannot be valid if only one round-trip authority condition holds");
  }

  const auto& direct_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::Direct);
  const auto direct_contract = evidence::contract_for(direct_fixture.family);
  auto terminal_only = projected(direct_fixture, identity);
  terminal_only.events = {terminal_only.events.back()};
  terminal_only.events.front().sequence = 1;
  terminal_only.events.front().event_id = "historical-terminal-only";
  terminal_only.classification = evidence::classify(terminal_only);
  check(!release::validate_release_projection(terminal_only, direct_contract, identity),
        "terminal-only causal evidence is rejected");

  auto manual_causal = projected(direct_fixture, identity);
  manual_causal.classification.causal_valid = !manual_causal.classification.causal_valid;
  check(!release::validate_release_projection(manual_causal, direct_contract, identity),
        "manual causal boolean assignment is rejected");
  auto stale_envelope_projection = projected(direct_fixture, identity);
  stale_envelope_projection.tested_remediation_commit =
      "6e1cac0d9d1b05d3f95ed3b7ce2f932360787574";
  stale_envelope_projection.tested_source_commit =
      stale_envelope_projection.tested_remediation_commit;
  stale_envelope_projection.classification = evidence::classify(stale_envelope_projection);
  check(!release::validate_release_projection(stale_envelope_projection, direct_contract, identity),
        "reconstruction rejects uniformly repeated stale envelope provenance");

  const auto& shared_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::SharedTwoConsumer);
  const auto shared_contract = evidence::contract_for(shared_fixture.family);
  auto no_reuse = projected(shared_fixture, identity);
  no_reuse.events.erase(std::remove_if(no_reuse.events.begin(), no_reuse.events.end(),
                                       [](const auto& event) {
                                         return event.kind == evidence::EvidenceKind::LemmaReuseSelected;
                                       }), no_reuse.events.end());
  no_reuse.classification = evidence::classify(no_reuse);
  check(release::validate_release_projection(no_reuse, shared_contract, identity) &&
            !no_reuse.classification.causal_valid &&
            no_reuse.classification.scientific_failure,
        "consumer closure without compatible verified reuse remains a valid scientific miss");
  auto no_root = projected(shared_fixture, identity);
  no_root.events.erase(std::remove_if(no_root.events.begin(), no_root.events.end(),
                                      [](const auto& event) {
                                        return event.kind == evidence::EvidenceKind::RootObligationCreated ||
                                            event.kind == evidence::EvidenceKind::RootDischarged;
                                      }), no_root.events.end());
  no_root.classification = evidence::classify(no_root);
  check(release::validate_release_projection(no_root, shared_contract, identity) &&
            !no_root.classification.causal_valid &&
            no_root.classification.scientific_failure,
        "root proof without root lifecycle evidence remains a valid scientific miss");

  const auto& reverify_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::Reverification);
  const auto reverify_contract = evidence::contract_for(reverify_fixture.family);
  auto same_request = projected(reverify_fixture, identity);
  std::vector<std::size_t> episodes;
  for (std::size_t i = 0; i < same_request.events.size(); ++i)
    if (same_request.events[i].kind == evidence::EvidenceKind::VerificationEpisodeStarted)
      episodes.push_back(i);
  if (episodes.size() >= 2) {
    same_request.events[episodes[1]].request_id = same_request.events[episodes[0]].request_id;
    same_request.events[episodes[1]].verification_episode_id =
        same_request.events[episodes[0]].verification_episode_id;
  }
  same_request.classification = evidence::classify(same_request);
  check(!release::validate_release_projection(same_request, reverify_contract, identity),
        "same synthetic request or verification episode is rejected");

  const auto& exact_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::ExactCounterexample);
  const auto exact_contract = evidence::contract_for(exact_fixture.family);
  auto no_certificate = projected(exact_fixture, identity);
  no_certificate.events.erase(std::remove_if(no_certificate.events.begin(), no_certificate.events.end(),
                                             [](const auto& event) {
                                               return event.kind == evidence::EvidenceKind::ExactCounterexampleAccepted;
                                             }), no_certificate.events.end());
  no_certificate.classification = evidence::classify(no_certificate);
  check(!release::validate_release_projection(no_certificate, exact_contract, identity),
        "terminal-only or uncertified exact falsification is rejected");

  const auto& missing_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::MissingPremise);
  const auto missing_contract = evidence::contract_for(missing_fixture.family);
  auto missing_budget = projected(missing_fixture, identity);
  missing_budget.observed = "RESOURCE_BUDGET_ENDED";
  missing_budget.classification = evidence::classify(missing_budget);
  check(!release::validate_release_projection(missing_budget, missing_contract, identity),
        "missing premise relabeled as budget exhaustion is rejected");

  const auto& unsupported_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::UnsupportedLanguage);
  const auto unsupported_contract = evidence::contract_for(unsupported_fixture.family);
  auto unsupported_open = projected(unsupported_fixture, identity);
  unsupported_open.observed = "OPEN";
  unsupported_open.classification = evidence::classify(unsupported_open);
  check(!release::validate_release_projection(unsupported_open, unsupported_contract, identity),
        "unsupported language relabeled OPEN is rejected");

  const auto& distractor_fixture = fixture_for(fixtures, evidence::DiagnosticFamily::SafeOpen);
  const auto distractor_contract = evidence::contract_for(distractor_fixture.family);
  const auto safe_open = projected(distractor_fixture, identity);
  check(release::validate_release_projection(safe_open, distractor_contract, identity),
        "safe OPEN with typed scope compatibility remains infrastructure-valid");

  std::ifstream attempt12("reports/opforge_v3_8d_attempt12_case_ledger.json");
  const std::string attempt12_text((std::istreambuf_iterator<char>(attempt12)),
                                   std::istreambuf_iterator<char>());
  check(attempt12_text.find("typed production termination adapter") != std::string::npos &&
            !release::validate_release_projection(terminal_only, direct_contract, identity),
        "Attempt #12 terminal-only historical control cannot enter the release path");

  std::cout << "assertions=" << assertions << " failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
