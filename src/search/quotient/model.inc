const char* to_string(ReductionKind value) {
  switch (value) {
    case ReductionKind::Lossless: return "lossless";
    case ReductionKind::Lossy: return "lossy";
    case ReductionKind::Unresolved: return "unresolved";
    case ReductionKind::Retained: return "retained";
  }
  return "unknown";
}

const char* to_string(ReductionReason value) {
  switch (value) {
    case ReductionReason::RetainedRepresentative: return "RETAINED_REPRESENTATIVE";
    case ReductionReason::TypeInvalid: return "TYPE_INVALID";
    case ReductionReason::RegimeIncompatible: return "REGIME_INCOMPATIBLE";
    case ReductionReason::ExactDuplicate: return "EXACT_DUPLICATE";
    case ReductionReason::CanonicalDuplicate: return "CANONICAL_DUPLICATE";
    case ReductionReason::ProvenEquivalent: return "PROVEN_EQUIVALENT";
    case ReductionReason::SymmetryEquivalent: return "SYMMETRY_EQUIVALENT";
    case ReductionReason::KnownConsequence: return "KNOWN_CONSEQUENCE";
    case ReductionReason::Degenerate: return "DEGENERATE";
    case ReductionReason::DominatedLossless: return "DOMINATED_LOSSLESS";
    case ReductionReason::DepthLimit: return "DEPTH_LIMIT";
    case ReductionReason::FrontierBudget: return "FRONTIER_BUDGET";
    case ReductionReason::ResourceLimit: return "RESOURCE_LIMIT";
    case ReductionReason::Unsupported: return "UNSUPPORTED";
    case ReductionReason::Unknown: return "UNKNOWN";
  }
  return "UNKNOWN";
}

const char* to_string(TerminationStatus value) {
  switch (value) {
    case TerminationStatus::ExhaustedRelativeSpace: return "EXHAUSTED_RELATIVE_SPACE";
    case TerminationStatus::BudgetEnded: return "BUDGET_ENDED";
    case TerminationStatus::ResourceLimit: return "RESOURCE_LIMIT";
    case TerminationStatus::InvalidScope: return "INVALID_SCOPE";
    case TerminationStatus::IncompleteUnknown: return "INCOMPLETE_UNKNOWN";
    case TerminationStatus::Failed: return "FAILED";
  }
  return "FAILED";
}

void SearchScope::refresh_id() { id = semantic::deterministic_id("search_scope", canonical()); }
std::string SearchScope::canonical() const {
  return list("search_scope", {theory_id, theory_version, grammar_id, list("allowed", allowed_construction_kinds),
                                std::to_string(max_depth), std::to_string(candidate_budget),
                                std::to_string(frontier_budget), std::to_string(resource_limit_ms),
                                equivalence_theory_id, context_id, regime.canonical(), std::to_string(deterministic_seed)});
}
bool SearchScope::valid(std::string* reason) const {
  if (theory_id.empty() || theory_version.empty()) { if (reason) *reason = "theory identity/version is missing"; return false; }
  if (grammar_id.empty()) { if (reason) *reason = "grammar/rule set is missing"; return false; }
  if (equivalence_theory_id.empty()) { if (reason) *reason = "equivalence theory is missing"; return false; }
  if (context_id.empty()) { if (reason) *reason = "context identity is missing"; return false; }
  return true;
}

void Construction::refresh_id() { id = semantic::deterministic_id("construction", canonical()); }
std::string Construction::canonical() const {
  return list("construction", {grammar_rule, std::to_string(depth), std::to_string(ordinal), expression_canonical(expression),
                                list("side_conditions", canonical_values(side_conditions, [](const auto& item) { return item.canonical(); })),
                                proposition ? proposition->canonical() : "none"});
}

void SymmetryRule::refresh_id() { id = semantic::deterministic_id("symmetry", canonical()); }
std::string SymmetryRule::canonical() const {
  return list("symmetry", {name, domain, context_id, regime.canonical(), expression_canonical(source),
                            expression_canonical(target), certificate.canonical()});
}

std::string EquivalenceCertificate::canonical() const {
  return list("equivalence_certificate", {to_string(reason), rule_id, source_construction_id, context_id, regime_id, detail});
}
std::string EquivalenceMember::canonical() const {
  return list("equivalence_member", {construction_id, structural_key, certificate.canonical()});
}
std::string EquivalenceClass::canonical() const {
  return list("equivalence_class", {id, structural_key, representative.canonical(), semantic::to_string(type_status),
                                     type.canonical(), std::to_string(member_count), member_digest,
                                     list("members", canonical_values(members, [](const auto& item) { return item.canonical(); }), false)});
}
std::string LedgerRecord::canonical() const {
  return list("ledger_record", {construction_id, to_string(kind), to_string(reason), class_id, representative_id, detail});
}
void PruningLedger::record(const LedgerRecord& entry, bool retain_record) {
  ++counts[entry.reason];
  if (retain_record) records.push_back(entry);
  const auto compact = (record_digest.empty() ? "seed" : record_digest) + std::string("|") +
                       to_string(entry.reason) + "|" + entry.construction_id + "|" + entry.class_id;
  record_digest = semantic::deterministic_id("ledger_digest", retain_record ? compact + "|" + entry.detail : compact);
}
std::size_t PruningLedger::count(ReductionReason reason) const {
  const auto found = counts.find(reason);
  return found == counts.end() ? 0 : found->second;
}
std::string PruningLedger::canonical() const {
  std::vector<std::string> count_values;
  for (const auto& [reason, count_value] : counts)
    count_values.push_back(list("count", {to_string(reason), std::to_string(count_value)}));
  return list("ledger", {list("counts", count_values, false), record_digest,
                          list("records", canonical_values(records, [](const auto& item) { return item.canonical(); }), false)});
}

std::string QuotientSearchResult::canonical() const {
  return list("quotient_result", {scope.canonical(), to_string(termination), termination_reason,
                                  list("metrics", {std::to_string(metrics.raw_constructions), std::to_string(metrics.type_valid),
                                                    std::to_string(metrics.type_invalid), std::to_string(metrics.type_unknown),
                                                    std::to_string(metrics.regime_compatible), std::to_string(metrics.regime_incompatible),
                                                    std::to_string(metrics.regime_unknown), std::to_string(metrics.lossless_reductions),
                                                    std::to_string(metrics.lossy_reductions), std::to_string(metrics.unresolved_candidates),
                                                    std::to_string(metrics.retained_classes), std::to_string(metrics.peak_retained_frontier)}),
                                  ledger.canonical(), list("classes", canonical_values(classes, [](const auto& item) { return item.canonical(); }))});
}

std::string canonical_structural_key(const ExpressionPtr& expression, const Context& context,
                                     const ValidityRegime& regime, const TypeRef& type) {
  return list("structural_key", {expression_canonical(expression), context.id, regime.canonical(), type.canonical()});
}
