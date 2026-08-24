#include "opforge/research/v3/lemma.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string canonical_values(std::string tag, const std::vector<T>& values, F function,
                             bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  return list(std::move(tag), std::move(result), sort_values);
}

bool contains(const std::vector<StableId>& values, const StableId& value) {
  return std::find(values.begin(), values.end(), value) != values.end();
}

bool subset(const std::vector<StableId>& required, const std::vector<StableId>& visible) {
  return std::all_of(required.begin(), required.end(), [&](const auto& value) { return contains(visible, value); });
}

bool same_context(const semantic::Context& left, const semantic::Context& right) {
  return left.canonical() == right.canonical();
}

bool same_regime(const semantic::ValidityRegime& left, const semantic::ValidityRegime& right) {
  return left.canonical() == right.canonical();
}

bool accepted_formal_status(formal25::FormalProofStatus status) {
  return status == formal25::FormalProofStatus::FormallyVerifiedNoExtraAxioms ||
         status == formal25::FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises ||
         status == formal25::FormalProofStatus::FormallyVerifiedFromContextAssumptions ||
         status == formal25::FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms;
}

bool forbidden_trust_statement(const semantic::Judgment& statement) {
  if (statement.status == semantic::EpistemicStatus::NumericalSupport) return true;
  return statement.kind == semantic::JudgmentKind::Approximation ||
         statement.kind == semantic::JudgmentKind::Correspondence ||
         statement.kind == semantic::JudgmentKind::Analogy;
}

bool theory_contains_trusted(const semantic::Theory& theory, const StableId& id) {
  for (const auto& fact : theory.facts) {
    if (fact.id != id) continue;
    return fact.status == semantic::EpistemicStatus::StructuralDerivation ||
           fact.status == semantic::EpistemicStatus::SymbolicVerification ||
           fact.status == semantic::EpistemicStatus::FormalVerification;
  }
  return false;
}

bool dependency_is_trusted(const LemmaRepository& repository, const semantic::Theory& theory,
                           const LemmaDependency& dependency) {
  const auto* record = repository.find(dependency.dependency_id);
  return (record && record->trusted && !record->invalidated) ||
         theory_contains_trusted(theory, dependency.dependency_id);
}

bool dependencies_satisfied(const LemmaRepository& repository, const semantic::Theory& theory,
                            const std::vector<LemmaDependency>& dependencies) {
  bool has_alternative = false;
  bool alternative_satisfied = false;
  for (const auto& dependency : dependencies) {
    const bool satisfied = dependency_is_trusted(repository, theory, dependency);
    if (dependency.kind == LemmaDependencyKind::Required && !satisfied) return false;
    if (dependency.kind == LemmaDependencyKind::Alternative) {
      has_alternative = true;
      alternative_satisfied = alternative_satisfied || satisfied;
    }
  }
  return !has_alternative || alternative_satisfied;
}

bool exact_evidence_matches(const LemmaRecord& lemma, const LemmaPromotionEvidence& evidence,
                            const semantic::Theory& theory, std::string* reason) {
  if (!evidence.exact_request || !evidence.exact_certificate) {
    if (reason) *reason = "exact lemma promotion requires a Layer-19 request and certificate";
    return false;
  }
  const auto& request = *evidence.exact_request;
  const auto& certificate = *evidence.exact_certificate;
  if (request.target.canonical() != lemma.statement.canonical() ||
      !same_context(request.context, lemma.context) || !same_regime(request.regime, lemma.regime)) {
    if (reason) *reason = "exact certificate target, context, or regime does not match lemma";
    return false;
  }
  if (certificate.obligation_id != request.obligation_id ||
      certificate.context_digest != request.context.id || certificate.regime_digest != request.regime.id ||
      certificate.result != verification::VerificationResultKind::VerifiedAtDeclaredLevel ||
      certificate.counterexample_kind != verification::CounterexampleKind::None ||
      certificate.validity == verification::CertificateValidity::Invalidated) {
    if (reason) *reason = "certificate is not a valid exact verification result";
    return false;
  }
  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(certificate, request, theory);
  if (!replay.valid || replay.replayed.validity != verification::CertificateValidity::Valid ||
      replay.replayed.result != verification::VerificationResultKind::VerifiedAtDeclaredLevel) {
    if (reason) *reason = replay.reason.empty() ? "exact certificate replay failed" : replay.reason;
    return false;
  }
  return true;
}

bool formal_evidence_matches(const LemmaRecord& lemma, const LemmaPromotionEvidence& evidence,
                             std::string* reason) {
  if (!evidence.formal_request || !evidence.formal_certificate) {
    if (reason) *reason = "formal lemma promotion requires a Layer-25 request and certificate";
    return false;
  }
  const auto& request = *evidence.formal_request;
  const auto& certificate = *evidence.formal_certificate;
  const auto expected_context = semantic::deterministic_id("layer25-context", request.context.canonical());
  const auto expected_regime = semantic::deterministic_id("layer25-regime", request.regime.canonical());
  const auto expected_target = semantic::deterministic_id("layer25-target", request.target.canonical());
  if (request.target.canonical() != lemma.statement.canonical() ||
      !same_context(request.context, lemma.context) || !same_regime(request.regime, lemma.regime) ||
      certificate.obligation_id != request.obligation_id ||
      certificate.context_digest != expected_context || certificate.regime_digest != expected_regime ||
      certificate.target_digest != expected_target || !accepted_formal_status(certificate.status) ||
      certificate.replay_status != "PASS") {
    if (reason) *reason = "formal certificate is unsupported, mismatched, or not replay-valid";
    return false;
  }
  return true;
}

}  // namespace

const char* to_string(LemmaLifecycleState value) {
  switch (value) {
    case LemmaLifecycleState::Generated: return "GENERATED";
    case LemmaLifecycleState::Open: return "OPEN";
    case LemmaLifecycleState::StructurallySupported: return "STRUCTURALLY_SUPPORTED";
    case LemmaLifecycleState::VerificationPending: return "VERIFICATION_PENDING";
    case LemmaLifecycleState::VerifiedExact: return "VERIFIED_EXACT";
    case LemmaLifecycleState::VerifiedFormal: return "VERIFIED_FORMAL";
    case LemmaLifecycleState::TrustedDerived: return "TRUSTED_DERIVED";
    case LemmaLifecycleState::Invalidated: return "INVALIDATED";
    case LemmaLifecycleState::Falsified: return "FALSIFIED";
    case LemmaLifecycleState::Unsupported: return "UNSUPPORTED";
  }
  return "UNKNOWN";
}

const char* to_string(LemmaDependencyKind value) {
  switch (value) {
    case LemmaDependencyKind::Required: return "REQUIRED";
    case LemmaDependencyKind::Alternative: return "ALTERNATIVE";
  }
  return "UNKNOWN";
}

std::string LemmaDependency::canonical() const {
  return list("lemma_dependency", {dependency_id, to_string(kind)}, false);
}

std::string LemmaConsumerReference::canonical() const {
  return list("lemma_consumer", {state_id, goal_id, strategy_id, branch_scope}, false);
}

std::string LemmaRecord::identity_canonical() const {
  return list("lemma_identity", {statement.canonical(), context.canonical(), regime.canonical(),
                                  canonical_values("assumptions", assumption_scope,
                                                   [](const auto& value) { return value; }),
                                  branch_scope}, false);
}

void LemmaRecord::refresh_id() {
  lemma_id = semantic::deterministic_id("v3.5-lemma", identity_canonical());
}

std::string LemmaRecord::canonical() const {
  return list("lemma_record", {identity_canonical(), lemma_id, origin_state_id, origin_strategy_id,
                                generation_provenance.canonical(),
                                canonical_values("dependencies", dependencies,
                                                 [](const auto& value) { return value.canonical(); }),
                                canonical_values("obligations", proof_obligations,
                                                 [](const auto& value) { return value.canonical(); }),
                                canonical_values("requests", verification_request_ids,
                                                 [](const auto& value) { return value; }),
                                canonical_values("certificates", verification_certificate_ids,
                                                 [](const auto& value) { return value; }),
                                canonical_values("evidence", evidence_refs,
                                                 [](const auto& value) { return value; }),
                                to_string(lifecycle), trusted ? "trusted" : "not_trusted",
                                invalidated ? "invalidated" : "valid", std::to_string(reuse_count),
                                canonical_values("consumers", consumers,
                                                 [](const auto& value) { return value.canonical(); })},
              false);
}

std::string LemmaPromotionEvidence::canonical() const {
  return list("lemma_promotion_evidence", {to_string(route),
                                             canonical_values("refs", evidence_refs,
                                                              [](const auto& value) { return value; }),
                                             exact_request ? exact_request->canonical() : std::string{},
                                             exact_certificate ? exact_certificate->canonical() : std::string{},
                                             formal_request ? formal_request->canonical() : std::string{},
                                             formal_certificate ? formal_certificate->canonical() : std::string{},
                                             allow_trusted_structural_derivation ? "allow-structural" : "no-structural"},
            false);
}

const LemmaRecord* LemmaRepository::find(const StableId& lemma_id) const {
  const auto it = std::find_if(records.begin(), records.end(), [&](const auto& record) {
    return record.lemma_id == lemma_id;
  });
  return it == records.end() ? nullptr : &*it;
}

LemmaRecord* LemmaRepository::find_mutable(const StableId& lemma_id) {
  const auto it = std::find_if(records.begin(), records.end(), [&](auto& record) {
    return record.lemma_id == lemma_id;
  });
  return it == records.end() ? nullptr : &*it;
}

const LemmaRecord* LemmaRepository::find_identity(const LemmaRecord& candidate) const {
  const auto it = std::find_if(records.begin(), records.end(), [&](const auto& record) {
    return record.identity_canonical() == candidate.identity_canonical();
  });
  return it == records.end() ? nullptr : &*it;
}

bool LemmaRepository::record_candidate(LemmaRecord candidate, std::string* reason) {
  if (candidate.statement.id.empty()) candidate.statement.refresh_id();
  if (candidate.context.id.empty()) candidate.context.refresh_id();
  if (candidate.regime.id.empty()) candidate.regime.refresh_id();
  if (candidate.lemma_id.empty()) candidate.refresh_id();
  if (candidate.trusted || candidate.invalidated || candidate.lifecycle == LemmaLifecycleState::TrustedDerived ||
      candidate.lifecycle == LemmaLifecycleState::VerifiedExact || candidate.lifecycle == LemmaLifecycleState::VerifiedFormal) {
    if (reason) *reason = "candidate recording cannot insert trusted or verified state";
    return false;
  }
  if (const auto* existing = find_identity(candidate)) {
    if (existing->lemma_id == candidate.lemma_id) {
      if (reason) *reason = "equivalent lemma candidate already recorded";
      return false;
    }
    if (reason) *reason = "canonical-equivalent lemma candidate deduplicated";
    return false;
  }
  candidate.lifecycle = candidate.lifecycle == LemmaLifecycleState::StructurallySupported
                           ? candidate.lifecycle
                           : LemmaLifecycleState::Generated;
  candidate.trusted = false;
  records.push_back(std::move(candidate));
  return true;
}

LemmaPromotionResult LemmaRepository::promote_verified(const StableId& lemma_id,
                                                       LemmaPromotionEvidence evidence,
                                                       const semantic::Theory& theory) {
  LemmaPromotionResult result;
  const auto* existing = find(lemma_id);
  if (!existing) {
    result.reason = "lemma candidate does not exist";
    return result;
  }
  if (existing->invalidated || existing->lifecycle == LemmaLifecycleState::Falsified) {
    result.reason = "invalidated or falsified lemma cannot be trusted";
    return result;
  }
  if (forbidden_trust_statement(existing->statement)) {
    result.reason = "numerical, approximation, correspondence, or analogy statements cannot be trusted as lemmas";
    return result;
  }
  if (evidence.route == TrustRoute::TrustedStructuralDerivation &&
      existing->statement.status == semantic::EpistemicStatus::Unresolved) {
    result.reason = "an unresolved or partial structural fact cannot be promoted without verification";
    return result;
  }
  if (!dependencies_satisfied(*this, theory, existing->dependencies)) {
    result.reason = "trust-critical lemma dependency is not trusted";
    return result;
  }
  std::string reason;
  bool valid = false;
  LemmaLifecycleState verified_state = LemmaLifecycleState::VerificationPending;
  if (evidence.route == TrustRoute::ExactVerificationCertificate) {
    valid = exact_evidence_matches(*existing, evidence, theory, &reason);
    verified_state = LemmaLifecycleState::VerifiedExact;
  } else if (evidence.route == TrustRoute::FormalVerificationCertificate) {
    valid = formal_evidence_matches(*existing, evidence, &reason);
    verified_state = LemmaLifecycleState::VerifiedFormal;
  } else if (evidence.route == TrustRoute::TrustedStructuralDerivation) {
    valid = evidence.allow_trusted_structural_derivation && !evidence.evidence_refs.empty();
    if (!valid) reason = "structural trust promotion requires the existing explicit structural route";
    verified_state = LemmaLifecycleState::StructurallySupported;
  }
  if (!valid) {
    result.reason = reason.empty() ? "lemma promotion evidence rejected" : reason;
    return result;
  }
  auto* record = find_mutable(lemma_id);
  // Trusted visibility needs a stable knowledge-reference ID.  The semantic
  // Judgment canonical deliberately excludes its storage ID, so assigning
  // the lemma identity here preserves mathematical identity while allowing
  // planner/generator dependency edges to point to the lemma itself.
  record->statement.id = record->lemma_id;
  record->lifecycle = verified_state;
  record->trusted = true;
  record->invalidated = false;
  record->evidence_refs.insert(record->evidence_refs.end(), evidence.evidence_refs.begin(), evidence.evidence_refs.end());
  if (evidence.exact_request) record->verification_request_ids.push_back(evidence.exact_request->id);
  if (evidence.exact_certificate) record->verification_certificate_ids.push_back(evidence.exact_certificate->id);
  if (evidence.formal_request) record->verification_request_ids.push_back(evidence.formal_request->obligation_id);
  if (evidence.formal_certificate) record->verification_certificate_ids.push_back(evidence.formal_certificate->id);
  if (record->lifecycle == LemmaLifecycleState::VerifiedExact || record->lifecycle == LemmaLifecycleState::VerifiedFormal) {
    record->lifecycle = LemmaLifecycleState::TrustedDerived;
  }
  result.accepted = true;
  result.lemma = *record;
  result.reason = "lemma promoted through accepted trust route";
  return result;
}

LemmaReuseResult LemmaRepository::record_reuse(const StableId& lemma_id,
                                              const semantic::Context& context,
                                              const semantic::ValidityRegime& regime,
                                              const std::vector<StableId>& visible_assumptions,
                                              const StableId& branch_scope,
                                              LemmaConsumerReference consumer) {
  LemmaReuseResult result;
  auto* record = find_mutable(lemma_id);
  if (!record) {
    result.reason = "lemma does not exist";
    return result;
  }
  const auto available = available_trusted(context, regime, visible_assumptions, branch_scope);
  if (std::find(available.begin(), available.end(), record) == available.end()) {
    result.reason = "lemma is not trusted or is outside the consumer scope";
    return result;
  }
  if (std::find_if(record->consumers.begin(), record->consumers.end(), [&](const auto& item) {
        // state_id is an event provenance value and changes after every
        // lifecycle transition.  Consumer identity is the stable mathematical
        // edge (goal, strategy, branch); otherwise the same closure can be
        // re-enqueued indefinitely under fresh state IDs.
        return item.goal_id == consumer.goal_id &&
               item.strategy_id == consumer.strategy_id &&
               item.branch_scope == consumer.branch_scope;
      }) != record->consumers.end()) {
    result.reason = "duplicate lemma reuse event";
    return result;
  }
  record->consumers.push_back(std::move(consumer));
  ++record->reuse_count;
  result.accepted = true;
  result.lemma = *record;
  result.reason = "trusted lemma reuse recorded";
  return result;
}

std::vector<const LemmaRecord*> LemmaRepository::available_trusted(const semantic::Context& context,
                                                                   const semantic::ValidityRegime& regime,
                                                                   const std::vector<StableId>& visible_assumptions,
                                                                   const StableId& branch_scope) const {
  std::vector<const LemmaRecord*> result;
  for (const auto& record : records) {
    if (!record.trusted || record.invalidated || record.lifecycle == LemmaLifecycleState::Invalidated ||
        record.lifecycle == LemmaLifecycleState::Falsified || !same_context(record.context, context) ||
        !same_regime(record.regime, regime) || !subset(record.assumption_scope, visible_assumptions)) continue;
    if (!record.branch_scope.empty() && record.branch_scope != branch_scope) continue;
    result.push_back(&record);
  }
  std::sort(result.begin(), result.end(), [](const auto* left, const auto* right) {
    return left->lemma_id < right->lemma_id;
  });
  return result;
}

std::vector<StableId> LemmaRepository::invalidate(const StableId& dependency_id) {
  std::vector<StableId> invalidated;
  if (!contains(invalidation_history, dependency_id)) invalidation_history.push_back(dependency_id);
  std::vector<StableId> frontier{dependency_id};
  while (!frontier.empty()) {
    const auto current = frontier.back();
    frontier.pop_back();
    for (auto& record : records) {
      const bool directly_depends = std::any_of(record.dependencies.begin(), record.dependencies.end(),
                                                [&](const auto& dependency) { return dependency.dependency_id == current; });
      if (record.lemma_id != current && !directly_depends) continue;
      if (record.invalidated) continue;
      record.invalidated = true;
      record.trusted = false;
      record.lifecycle = LemmaLifecycleState::Invalidated;
      invalidated.push_back(record.lemma_id);
      frontier.push_back(record.lemma_id);
    }
  }
  std::sort(invalidated.begin(), invalidated.end());
  return invalidated;
}

std::vector<StableId> LemmaRepository::stale_consumers() const {
  std::vector<StableId> result;
  for (const auto& record : records) {
    if (!record.invalidated) continue;
    for (const auto& consumer : record.consumers) {
      if (!contains(result, consumer.goal_id)) result.push_back(consumer.goal_id);
    }
  }
  std::sort(result.begin(), result.end());
  return result;
}

std::string LemmaRepository::canonical() const {
  return list("lemma_repository", {canonical_values("records", records,
                                                     [](const auto& value) { return value.canonical(); }),
                                    canonical_values("invalidation_history", invalidation_history,
                                                     [](const auto& value) { return value; })}, false);
}

}  // namespace opforge::research::v3
