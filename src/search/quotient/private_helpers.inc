using semantic::ConstraintRelation;
using semantic::Expression;
using semantic::JudgmentKind;
using semantic::RegimeCompatibility;
using semantic::RewriteDirection;

std::string token(const std::string& value) {
  return std::to_string(value.size()) + ":" + value;
}

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

template <typename T, typename F>
std::vector<std::string> canonical_values(const std::vector<T>& values, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  if (sort_values) std::sort(result.begin(), result.end());
  return result;
}

std::string expression_canonical(const ExpressionPtr& expression) {
  return expression ? expression->canonical() : "null";
}

bool same_expression(const ExpressionPtr& left, const ExpressionPtr& right) {
  return expression_canonical(left) == expression_canonical(right);
}

bool trusted_status(EpistemicStatus status) {
  return status == EpistemicStatus::StructuralDerivation ||
         status == EpistemicStatus::SymbolicVerification ||
         status == EpistemicStatus::FormalVerification;
}

bool trusted_evidence(const Judgment& judgment) {
  return std::any_of(judgment.evidence.begin(), judgment.evidence.end(), [](const auto& evidence) {
    return evidence.type == "machine_executable_equality" || evidence.type == "type_checked" ||
           evidence.type == "symbolic_derivation" || evidence.type == "formal_certificate";
  });
}
bool trusted_proposition(const Judgment& judgment, const Theory& theory, const Context& context) {
  if (judgment.kind != JudgmentKind::Equality && judgment.kind != JudgmentKind::Equivalence) return false;
  if (judgment.operands.size() != 2) return false;
  if (!judgment.context_id.empty() && judgment.context_id != context.id) return false;
  const auto regime = context.active_regime.compare(judgment.regime);
  if (regime == RegimeCompatibility::Incompatible || regime == RegimeCompatibility::Unknown) return false;
  const auto left = semantic::type_check(judgment.operands[0], theory, context);
  const auto right = semantic::type_check(judgment.operands[1], theory, context);
  if (left.status != TypeCheckStatus::Valid || right.status != TypeCheckStatus::Valid || left.type != right.type)
    return false;
  if (context.satisfies(judgment.side_conditions) != RegimeCompatibility::Compatible) return false;
  return trusted_status(judgment.status) || trusted_evidence(judgment);
}

bool same_proposition(const Judgment& left, const Judgment& right) {
  if (left.kind != right.kind || left.context_id != right.context_id ||
      left.regime.canonical() != right.regime.canonical() ||
      left.side_conditions.size() != right.side_conditions.size()) return false;
  const auto left_conditions = canonical_values(left.side_conditions, [](const auto& item) { return item.canonical(); });
  const auto right_conditions = canonical_values(right.side_conditions, [](const auto& item) { return item.canonical(); });
  if (left_conditions != right_conditions || left.operands.size() != 2 || right.operands.size() != 2) return false;
  const bool direct = same_expression(left.operands[0], right.operands[0]) &&
                      same_expression(left.operands[1], right.operands[1]);
  const bool reversed = (left.kind == JudgmentKind::Equality || left.kind == JudgmentKind::Equivalence) &&
                        same_expression(left.operands[0], right.operands[1]) &&
                        same_expression(left.operands[1], right.operands[0]);
  return direct || reversed;
}

ReductionKind reduction_kind(ReductionReason reason) {
  switch (reason) {
    case ReductionReason::TypeInvalid:
    case ReductionReason::RegimeIncompatible:
    case ReductionReason::ExactDuplicate:
    case ReductionReason::CanonicalDuplicate:
    case ReductionReason::ProvenEquivalent:
    case ReductionReason::SymmetryEquivalent:
    case ReductionReason::KnownConsequence:
    case ReductionReason::Degenerate:
    case ReductionReason::DominatedLossless:
      return ReductionKind::Lossless;
    case ReductionReason::DepthLimit:
    case ReductionReason::FrontierBudget:
    case ReductionReason::ResourceLimit:
      return ReductionKind::Lossy;
    case ReductionReason::Unsupported:
    case ReductionReason::Unknown:
      return ReductionKind::Unresolved;
    case ReductionReason::RetainedRepresentative:
      return ReductionKind::Retained;
  }
  return ReductionKind::Unresolved;
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char character : value) {
    switch (character) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << character; break;
    }
  }
  return out.str();
}

struct Alias {
  ExpressionPtr target;
  ReductionReason reason{ReductionReason::ProvenEquivalent};
  SemanticId rule_id;
  std::string detail;
};

struct SearchState {
  SearchScope scope;
  QuotientSearchOptions options;
  QuotientSearchResult result;
  std::map<std::string, std::size_t> classes_by_key;
  std::map<std::string, std::vector<Alias>> aliases;
  std::chrono::steady_clock::time_point started;
};

void add_member(EquivalenceClass& equivalence_class, const Construction& construction,
                const EquivalenceCertificate& certificate, bool retain) {
  ++equivalence_class.member_count;
  equivalence_class.member_digest = semantic::deterministic_id(
      "member_digest", equivalence_class.member_digest + "|" + construction.id + "|" + certificate.canonical());
  if (retain) equivalence_class.members.push_back({construction.id, equivalence_class.structural_key, certificate});
}

void ledger_record(SearchState& state, const LedgerRecord& entry) {
  state.result.ledger.record(entry, state.options.retain_ledger_records);
  if (state.options.ledger_sink) state.options.ledger_sink(entry);
  const auto kind = entry.kind;
  if (kind == ReductionKind::Lossless) ++state.result.metrics.lossless_reductions;
  if (kind == ReductionKind::Lossy) ++state.result.metrics.lossy_reductions;
  if (kind == ReductionKind::Unresolved) ++state.result.metrics.unresolved_candidates;
}

void terminal(SearchState& state, const Construction& construction, ReductionReason reason,
              SemanticId class_id = {}, SemanticId representative_id = {}, std::string detail = {}) {
  const auto kind = reduction_kind(reason);
  ledger_record(state, {construction.id, kind, reason, std::move(class_id), std::move(representative_id), std::move(detail)});
}

bool valid_symmetry_rule(const SymmetryRule& rule, const Theory& theory, const Context& context) {
  if (rule.name.empty() || rule.domain.empty() || !rule.source || !rule.target) return false;
  if (!rule.context_id.empty() && rule.context_id != context.id) return false;
  const auto regime = context.active_regime.compare(rule.regime);
  if (regime == RegimeCompatibility::Incompatible || regime == RegimeCompatibility::Unknown) return false;
  if (rule.certificate.kind != JudgmentKind::Equality && rule.certificate.kind != JudgmentKind::Equivalence) return false;
  if (rule.certificate.operands.size() != 2 ||
      !same_expression(rule.certificate.operands[0], rule.source) ||
      !same_expression(rule.certificate.operands[1], rule.target)) return false;
  return trusted_proposition(rule.certificate, theory, context);
}

void build_alias_index(SearchState& state, const Theory& theory, const Context& context,
                       const std::vector<SymmetryRule>& symmetry_rules) {
  for (const auto& fact : theory.facts) {
    if (!trusted_proposition(fact, theory, context)) continue;
    const auto left = fact.operands[0];
    const auto right = fact.operands[1];
    const auto reason = fact.kind == JudgmentKind::Equivalence
                            ? ReductionReason::ProvenEquivalent
                            : ReductionReason::ProvenEquivalent;
    const auto detail = fact.kind == JudgmentKind::Equivalence
                            ? "trusted Equivalence judgment"
                            : "trusted Equality judgment";
    state.aliases[expression_canonical(left)].push_back({right, reason, fact.id, detail});
    state.aliases[expression_canonical(right)].push_back({left, reason, fact.id, detail});
  }
  for (const auto& rule : symmetry_rules) {
    if (!valid_symmetry_rule(rule, theory, context)) continue;
    const auto id = rule.id.empty() ? semantic::deterministic_id("symmetry", rule.canonical()) : rule.id;
    state.aliases[expression_canonical(rule.source)].push_back(
        {rule.target, ReductionReason::SymmetryEquivalent, id, "explicit regime-scoped symmetry rule"});
    state.aliases[expression_canonical(rule.target)].push_back(
        {rule.source, ReductionReason::SymmetryEquivalent, id, "explicit regime-scoped symmetry rule"});
  }
  for (auto& [_, aliases] : state.aliases) {
    std::sort(aliases.begin(), aliases.end(), [](const auto& left, const auto& right) {
      if (left.reason != right.reason) return static_cast<int>(left.reason) < static_cast<int>(right.reason);
      if (left.rule_id != right.rule_id) return left.rule_id < right.rule_id;
      return expression_canonical(left.target) < expression_canonical(right.target);
    });
  }
}

bool known_consequence(const Construction& construction, const Theory& theory, const Context& context) {
  if (!construction.proposition) return false;
  const auto& proposition = *construction.proposition;
  if (!trusted_proposition(proposition, theory, context)) return false;
  return std::any_of(theory.facts.begin(), theory.facts.end(), [&](const auto& fact) {
    return trusted_proposition(fact, theory, context) && same_proposition(fact, proposition);
  });
}
