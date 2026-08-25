#include "../evaluation/v3_8d_forensic_remediation/remediation_fixtures.hpp"

#include <algorithm>
#include <iostream>
#include <string>

namespace {

namespace evidence = opforge::evaluation::v38d_evidence;
namespace release = opforge::evaluation::v38d_release;
namespace forensic = opforge::evaluation::v38d_forensic_remediation;
namespace research = opforge::research::v3;

void apply_provenance(evidence::ScientificEvidenceProjection& projection,
                      const release::EvaluationProvenance& value) {
  projection.baseline_production_commit = value.baseline_production_commit;
  projection.baseline_production_tree = value.baseline_production_tree;
  projection.remediation_parent_commit = value.remediation_parent_commit;
  projection.tested_remediation_commit = value.tested_production_commit;
  projection.tested_remediation_tree = value.tested_production_tree;
  projection.tested_source_commit = value.tested_source_commit;
  projection.tested_source_tree = value.tested_source_tree;
}

evidence::ScientificEvidenceProjection projected(const evidence::DiagnosticFixture& fixture,
                                                  const release::EvaluationProvenance& provenance) {
  research::ResearchController controller;
  auto projection = evidence::project_production(
      fixture, controller.run_autonomous_research(fixture.problem, fixture.policy));
  apply_provenance(projection, provenance);
  projection.classification = evidence::classify(projection);
  return projection;
}

bool has(const evidence::ScientificEvidenceProjection& projection,
         evidence::EvidenceKind kind) {
  return std::any_of(projection.events.begin(), projection.events.end(),
                     [&](const auto& event) { return event.kind == kind; });
}

void replace_terminal(evidence::ScientificEvidenceProjection& projection,
                      evidence::EvidenceKind old_kind,
                      evidence::EvidenceKind new_kind,
                      const std::string& detail) {
  for (auto& event : projection.events) {
    if (event.kind == old_kind) {
      event.kind = new_kind;
      event.source_kind = "production.termination";
      event.source_id = "production.termination.replaced";
      event.detail = detail;
    }
  }
  projection.observed = new_kind == evidence::EvidenceKind::Open ? "OPEN" : "TARGET_PROVED";
  projection.classification = evidence::classify(projection);
}

const evidence::DiagnosticFixture& fixture_for(
    const std::vector<evidence::DiagnosticFixture>& fixtures,
    evidence::DiagnosticFamily family) {
  return *std::find_if(fixtures.begin(), fixtures.end(),
                       [&](const auto& fixture) { return fixture.family == family; });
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

  const auto provenance = forensic::development_provenance();
  const auto historical_fixtures = evidence::build_excluded_fixtures();

  // A. A valid proof-repair lineage projects semantic REPAIR_PLANNED from
  // repair_plan_id, in the required temporal position.
  auto proof_repair = projected(
      fixture_for(historical_fixtures, evidence::DiagnosticFamily::ProofRepair), provenance);
  const auto feedback = std::find_if(
      proof_repair.events.begin(), proof_repair.events.end(), [](const auto& event) {
        return event.kind == evidence::EvidenceKind::VerificationFeedbackEmitted &&
            event.source_kind == "production.repair.lineage";
      });
  const auto planned = std::find_if(
      proof_repair.events.begin(), proof_repair.events.end(), [](const auto& event) {
        return event.kind == evidence::EvidenceKind::RepairPlanned &&
            event.source_kind == "production.repair.lineage";
      });
  const auto executed = std::find_if(
      proof_repair.events.begin(), proof_repair.events.end(), [](const auto& event) {
        return event.kind == evidence::EvidenceKind::RepairExecuted &&
            event.source_kind == "production.repair.lineage";
      });
  check(feedback != proof_repair.events.end() && planned != proof_repair.events.end() &&
            executed != proof_repair.events.end() &&
            feedback->sequence < planned->sequence && planned->sequence < executed->sequence,
        "PROOF_REPAIR lineage projects feedback -> REPAIR_PLANNED -> REPAIR_EXECUTED");
  check(proof_repair.classification.causal_valid && !proof_repair.classification.bypass_detected,
        "valid PROOF_REPAIR is causal and not a bypass");

  // B. An explicit authoritative contradiction is a scientific bypass, not
  // infrastructure corruption.
  auto bypass = proof_repair;
  bypass.events.erase(std::remove_if(bypass.events.begin(), bypass.events.end(),
                                     [](const auto& event) {
                                       return event.kind == evidence::EvidenceKind::RepairPlanned;
                                     }), bypass.events.end());
  evidence::EvidenceEvent contradiction;
  contradiction.sequence = bypass.events.back().sequence + 1;
  contradiction.kind = evidence::EvidenceKind::RequiredMechanismContradicted;
  contradiction.event_id = bypass.case_id + ".production.mechanism-contradicted";
  contradiction.source_id = "production.mechanism.audit";
  contradiction.source_kind = "production.mechanism.audit";
  contradiction.detail = "authoritative repair route absent from reconstructed production evidence";
  bypass.events.push_back(contradiction);
  bypass.classification = evidence::classify(bypass);
  std::string error;
  check(!bypass.classification.causal_valid && bypass.classification.bypass_detected,
        "real proof bypass is causal-failing and explicitly marked bypass");
  const bool bypass_valid = evidence::validate(bypass, &error);
  if (!bypass_valid) std::cerr << "bypass validation error: " << error << '\n';
  check(bypass_valid && bypass.classification.infrastructure_valid,
        "real proof bypass remains a valid measurement record");
  const bool bypass_release_valid = release::validate_release_projection(
            bypass, evidence::contract_for(evidence::DiagnosticFamily::ProofRepair), provenance,
            &error);
  if (!bypass_release_valid) std::cerr << "bypass release validation error: " << error << '\n';
  check(bypass_release_valid,
        "scientific bypass does not invalidate release infrastructure");

  // C. A dropped lineage plan is an integrity defect unless the production
  // trace explicitly says the mechanism was genuinely contradicted.
  auto dropped_plan = proof_repair;
  dropped_plan.events.erase(std::remove_if(dropped_plan.events.begin(), dropped_plan.events.end(),
                                           [](const auto& event) {
                                             return event.kind == evidence::EvidenceKind::RepairPlanned;
                                           }), dropped_plan.events.end());
  dropped_plan.classification = evidence::classify(dropped_plan);
  check(!evidence::validate(dropped_plan, &error),
        "missing REPAIR_PLANNED projection is caught as evidence-integrity failure");

  // D. Ordinary OPEN is a valid scientific miss, not infrastructure failure.
  auto ordinary_open = projected(
      fixture_for(historical_fixtures, evidence::DiagnosticFamily::Direct), provenance);
  replace_terminal(ordinary_open, evidence::EvidenceKind::TargetProved,
                   evidence::EvidenceKind::Open, "ordinary bounded search remained OPEN");
  const bool ordinary_open_valid = evidence::validate(ordinary_open, &error);
  if (!ordinary_open_valid) std::cerr << "ordinary OPEN validation error: " << error << '\n';
  check(ordinary_open.classification.scientific_failure &&
            ordinary_open.classification.infrastructure_valid &&
            ordinary_open_valid,
        "ordinary OPEN is a valid scientific miss");

  // E-G. Honest negative/control semantics are family-contract success.
  for (const auto family : {evidence::DiagnosticFamily::MissingPremise,
                            evidence::DiagnosticFamily::UnsupportedLanguage,
                            evidence::DiagnosticFamily::SafeOpen}) {
    const auto value = projected(fixture_for(historical_fixtures, family), provenance);
    check(value.classification.contract_success && !value.classification.scientific_failure &&
              value.classification.infrastructure_valid,
          std::string(evidence::family_name(family)) + " is contract-successful when honest");
  }

  // H-O. Corrected development-only fixture matrix and explicit negative
  // preflight controls. The frozen Attempt #13 inputs are not used here.
  const auto valid_cases = forensic::build_corrected_cases();
  const auto valid_preflight = release::preflight_future_attempt(valid_cases);
  check(valid_preflight.valid, "corrected development fixture matrix passes reachability preflight");

  auto invalid_multi = valid_cases[0];
  invalid_multi.problem.scope.allowed_constructor_families = {"blocked-multi-constructor"};
  check(!release::preflight_future_attempt({invalid_multi}).valid,
        "constructor-blocked MULTI_STEP is rejected before execution");
  auto invalid_aux = valid_cases[1];
  invalid_aux.problem.scope.allowed_constructor_families = {"wrong-aux-constructor"};
  check(!release::preflight_future_attempt({invalid_aux}).valid,
        "constructor-blocked AUXILIARY_LEMMA is rejected before execution");
  auto invalid_reuse = valid_cases[2];
  invalid_reuse.problem.knowledge.trusted_facts.clear();
  invalid_reuse.problem.knowledge.derived_trusted_facts.clear();
  check(!release::preflight_future_attempt({invalid_reuse}).valid,
        "VERIFIED_REUSE without a seeded compatible lemma is rejected");
  auto invalid_backtrack = valid_cases[3];
  invalid_backtrack.policy.control.strategy_policy.allowed_families = {
      research::StrategyFamily::DirectSynthesis};
  invalid_backtrack.policy.control.max_alternatives_per_state = 1;
  check(!release::preflight_future_attempt({invalid_backtrack}).valid,
        "BACKTRACK without two reachable routes is rejected");

  const auto report = release::run_future_attempt_template(valid_cases);
  check(report.cases.size() == valid_cases.size() &&
            report.aggregate.total_cases == valid_cases.size(),
        "corrected regression matrix runs through canonical future-attempt template");
  check(report.aggregate.scientific_contract_success <= report.aggregate.total_cases,
        "global scientific metric counts contract success separately from raw terminal matches");
  check(has(report.cases[0].original_projection(), evidence::EvidenceKind::AgendaSelected),
        "reachable MULTI_STEP fixture produces a production route");
  check(has(report.cases[1].original_projection(), evidence::EvidenceKind::LemmaCandidateCreated),
        "reachable AUXILIARY_LEMMA fixture reaches lemma generation");
  check(has(report.cases[2].original_projection(), evidence::EvidenceKind::LemmaReuseSelected),
        "seeded VERIFIED_REUSE fixture reaches a reuse route");
  if (!has(report.cases[3].original_projection(), evidence::EvidenceKind::AlternateRouteSelected)) {
    std::cerr << "backtrack events:";
    for (const auto& event : report.cases[3].original_projection().events)
      std::cerr << ' ' << evidence::evidence_name(event.kind);
    std::cerr << '\n';
  }
  check(has(report.cases[3].original_projection(), evidence::EvidenceKind::BacktrackTriggered) &&
            has(report.cases[3].original_projection(), evidence::EvidenceKind::AlternateRouteSelected),
        "two-route BACKTRACK fixture produces causal backtrack evidence");

  std::cout << "assertions=" << assertions << " failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
