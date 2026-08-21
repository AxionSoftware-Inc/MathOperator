namespace {

std::string token(const std::string& value) {
  return std::to_string(value.size()) + ":" + value;
}

std::string list(const std::string& tag, const std::vector<std::string>& values) {
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

std::string canonical_constraints(const std::vector<semantic::Constraint>& constraints) {
  std::vector<std::string> values;
  values.reserve(constraints.size());
  for (const auto& constraint : constraints) values.push_back(constraint.canonical());
  std::sort(values.begin(), values.end());
  return list("constraints", values);
}

std::string canonical_judgments(const std::vector<Judgment>& judgments) {
  std::vector<std::string> values;
  values.reserve(judgments.size());
  for (const auto& judgment : judgments) values.push_back(judgment.canonical());
  return list("judgments", values);
}

bool is_terminal_discharge(ProofObligationStatus status) {
  return status == ProofObligationStatus::DischargedTrustedFact ||
         status == ProofObligationStatus::DischargedStructuralDerivation ||
         status == ProofObligationStatus::DischargedSymbolicCertificate ||
         status == ProofObligationStatus::DischargedFormalCertificate;
}

bool is_non_numeric_discharge(ProofObligationStatus status) {
  return is_terminal_discharge(status);
}

bool evidence_satisfies(EvidenceLevel required, EvidenceLevel available) {
  // This is an explicit compatibility relation, not a numeric ranking.
  switch (required) {
    case EvidenceLevel::Structural:
      return available == EvidenceLevel::Structural || available == EvidenceLevel::TrustedFact ||
             available == EvidenceLevel::Symbolic || available == EvidenceLevel::Formal;
    case EvidenceLevel::TrustedFact:
      return available == EvidenceLevel::TrustedFact || available == EvidenceLevel::Symbolic ||
             available == EvidenceLevel::Formal;
    case EvidenceLevel::Symbolic:
      return available == EvidenceLevel::Symbolic || available == EvidenceLevel::Formal;
    case EvidenceLevel::Formal:
      return available == EvidenceLevel::Formal;
    case EvidenceLevel::NumericalSupportOnly:
      return available == EvidenceLevel::NumericalSupportOnly;
  }
  return false;
}

EvidenceLevel evidence_level_for_status(ProofObligationStatus status) {
  switch (status) {
    case ProofObligationStatus::DischargedTrustedFact: return EvidenceLevel::TrustedFact;
    case ProofObligationStatus::DischargedStructuralDerivation: return EvidenceLevel::Structural;
    case ProofObligationStatus::DischargedSymbolicCertificate: return EvidenceLevel::Symbolic;
    case ProofObligationStatus::DischargedFormalCertificate: return EvidenceLevel::Formal;
    case ProofObligationStatus::NumericallySupported: return EvidenceLevel::NumericalSupportOnly;
    default: return EvidenceLevel::Structural;
  }
}

ProofObligationStatus status_for_evidence(EvidenceLevel level, bool trusted_fact) {
  if (level == EvidenceLevel::NumericalSupportOnly) return ProofObligationStatus::NumericallySupported;
  if (level == EvidenceLevel::Formal) return ProofObligationStatus::DischargedFormalCertificate;
  if (level == EvidenceLevel::Symbolic) return ProofObligationStatus::DischargedSymbolicCertificate;
  if (trusted_fact) return ProofObligationStatus::DischargedTrustedFact;
  return ProofObligationStatus::DischargedStructuralDerivation;
}

bool is_weak_kind(semantic::JudgmentKind kind) {
  return kind == semantic::JudgmentKind::Analogy || kind == semantic::JudgmentKind::Correspondence ||
         kind == semantic::JudgmentKind::Approximation || kind == semantic::JudgmentKind::GenericRelation;
}

bool has_nonempty_provenance(const Provenance& provenance) {
  return !provenance.entries.empty() &&
         std::all_of(provenance.entries.begin(), provenance.entries.end(), [](const auto& entry) {
           return !entry.source_id.empty() && !entry.source_kind.empty();
         });
}

bool has_evidence_type(const Judgment& judgment, const std::set<std::string>& allowed) {
  return std::any_of(judgment.evidence.begin(), judgment.evidence.end(), [&](const auto& evidence) {
    return allowed.count(evidence.type) != 0;
  });
}

Provenance provenance_one(std::string source_id, std::string source_kind, std::string version,
                          std::string detail) {
  return {{{std::move(source_id), std::move(source_kind), std::move(version), std::move(detail)}}};
}

Evidence evidence_one(std::string type, std::string checker, std::string version, std::string result) {
  Evidence evidence;
  evidence.type = std::move(type);
  evidence.checker = std::move(checker);
  evidence.version = std::move(version);
  evidence.result = std::move(result);
  evidence.refresh_id();
  return evidence;
}

Judgment normalized(Judgment judgment, const Context& context) {
  if (judgment.context_id.empty()) judgment.context_id = context.id;
  if (judgment.regime.id.empty()) judgment.regime = context.active_regime;
  judgment.refresh_id();
  return judgment;
}

Judgment condition_judgment(const Context& context, const std::string& name, const std::string& payload) {
  Judgment judgment;
  judgment.kind = semantic::JudgmentKind::GenericRelation;
  judgment.context_id = context.id;
  judgment.regime = context.active_regime;
  judgment.relation_name = name;
  judgment.legacy_payload = payload;
  judgment.status = EpistemicStatus::Unresolved;
  judgment.refresh_id();
  return judgment;
}

Judgment definedness_judgment(const Context& context, const ExpressionPtr& expression) {
  Judgment judgment;
  judgment.kind = semantic::JudgmentKind::Definedness;
  judgment.context_id = context.id;
  judgment.regime = context.active_regime;
  judgment.operands = {expression};
  judgment.status = EpistemicStatus::Unresolved;
  judgment.refresh_id();
  return judgment;
}

struct FactMatch {
  const semantic::Judgment* fact{nullptr};
  reasoning::MatchStatus match_status{reasoning::MatchStatus::NoMatch};
  bool trusted{false};
  EvidenceLevel level{EvidenceLevel::Structural};
};


}  // namespace
