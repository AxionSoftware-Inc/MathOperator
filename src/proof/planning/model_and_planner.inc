const char* to_string(EvidenceLevel value) {
  switch (value) {
    case EvidenceLevel::Structural: return "STRUCTURAL";
    case EvidenceLevel::TrustedFact: return "TRUSTED_FACT";
    case EvidenceLevel::Symbolic: return "SYMBOLIC";
    case EvidenceLevel::Formal: return "FORMAL";
    case EvidenceLevel::NumericalSupportOnly: return "NUMERICAL_SUPPORT_ONLY";
  }
  return "UNKNOWN";
}

const char* to_string(ProofPlanStatus value) {
  switch (value) {
    case ProofPlanStatus::CompleteAtRequiredLevel: return "COMPLETE_AT_REQUIRED_LEVEL";
    case ProofPlanStatus::IncompleteOpenObligations: return "INCOMPLETE_OPEN_OBLIGATIONS";
    case ProofPlanStatus::BlockedUnknown: return "BLOCKED_UNKNOWN";
    case ProofPlanStatus::Falsified: return "FALSIFIED";
    case ProofPlanStatus::Contradicted: return "CONTRADICTED";
    case ProofPlanStatus::Cyclic: return "CYCLIC";
    case ProofPlanStatus::Unsupported: return "UNSUPPORTED";
    case ProofPlanStatus::InvalidDerivation: return "INVALID_DERIVATION";
  }
  return "UNSUPPORTED";
}

const char* to_string(ProofNodeKind value) {
  switch (value) {
    case ProofNodeKind::Obligation: return "OBLIGATION";
    case ProofNodeKind::RuleApplication: return "RULE_APPLICATION";
    case ProofNodeKind::Evidence: return "EVIDENCE";
  }
  return "OBLIGATION";
}

const char* to_string(ProofEdgeKind value) {
  switch (value) {
    case ProofEdgeKind::DependsOn: return "DEPENDS_ON";
    case ProofEdgeKind::DerivedBy: return "DERIVED_BY";
    case ProofEdgeKind::Alternative: return "ALTERNATIVE";
    case ProofEdgeKind::Supports: return "SUPPORTS";
  }
  return "DEPENDS_ON";
}

const char* to_string(ProofRuleKind value) {
  switch (value) {
    case ProofRuleKind::ExplicitRule: return "EXPLICIT_RULE";
    case ProofRuleKind::StructuralLineage: return "STRUCTURAL_LINEAGE";
    case ProofRuleKind::TypeCheck: return "TYPE_CHECK";
    case ProofRuleKind::RegimeCheck: return "REGIME_CHECK";
    case ProofRuleKind::SideCondition: return "SIDE_CONDITION";
    case ProofRuleKind::TrustedFact: return "TRUSTED_FACT";
  }
  return "EXPLICIT_RULE";
}

const char* to_string(CertificateStatus value) {
  switch (value) {
    case CertificateStatus::Unchecked: return "UNCHECKED";
    case CertificateStatus::Accepted: return "ACCEPTED";
    case CertificateStatus::Rejected: return "REJECTED";
    case CertificateStatus::Invalidated: return "INVALIDATED";
  }
  return "UNCHECKED";
}

void ProofCertificate::refresh_id() { id = semantic::deterministic_id("proof_certificate", canonical()); }
std::string ProofCertificate::canonical() const {
  return list("certificate", {obligation_id, backend, to_string(evidence_level), deterministic_payload,
                               to_string(status), provenance.canonical()});
}

void ProofRule::refresh_id() { id = semantic::deterministic_id("proof_rule", canonical()); }
std::string ProofRule::canonical() const {
  return list("proof_rule", {name, to_string(kind), pattern_context.canonical(), conclusion.canonical(),
                              canonical_judgments(premises), canonical_constraints(conditions), regime.canonical(),
                              provenance.canonical(), to_string(evidence_level), proof_safe ? "safe" : "unsafe"});
}

ProofRule proof_rule_from_goal_rule(const reasoning::GoalRule& source, bool proof_safe, ProofRuleKind kind) {
  ProofRule result;
  result.id = source.id;
  result.name = source.name;
  result.kind = kind;
  result.pattern_context = source.pattern_context;
  result.conclusion = source.conclusion;
  result.premises = source.premises;
  result.conditions = source.conditions;
  result.regime = source.regime;
  result.provenance = source.provenance;
  result.evidence_level = EvidenceLevel::Structural;
  result.proof_safe = proof_safe;
  return result;
}

void ProofPlanNode::refresh_id() {
  id = semantic::deterministic_id("proof_plan_node",
                                 list("node_identity", {to_string(kind), obligation_id, rule_id, certificate_id,
                                                         context_id, regime_id, label}));
}
std::string ProofPlanNode::canonical() const {
  return list("proof_plan_node", {id, to_string(kind), obligation_id, rule_id, certificate_id, context_id, regime_id,
                                  semantic::to_string(status), label, provenance.canonical()});
}

void ProofPlanEdge::refresh_id() {
  id = semantic::deterministic_id("proof_plan_edge",
                                 list("edge_identity", {source_id, target_id, to_string(kind), branch_id,
                                                         context_id, regime_id}));
}
std::string ProofPlanEdge::canonical() const {
  return list("proof_plan_edge", {id, source_id, target_id, to_string(kind), branch_id, context_id, regime_id,
                                   provenance.canonical()});
}

bool ProofPlanAccounting::consistent() const {
  return generated_obligations == unique_obligations + duplicate_obligations &&
         unique_obligations == automatically_discharged + open + unknown + falsified + contradicted + cyclic + unsupported +
                                      numerically_supported;
}

std::string ProofPlanAccounting::canonical() const {
  return list("proof_accounting", {std::to_string(generated_obligations), std::to_string(unique_obligations),
                                    std::to_string(duplicate_obligations), std::to_string(automatically_discharged),
                                    std::to_string(open), std::to_string(unknown), std::to_string(falsified),
                                    std::to_string(contradicted), std::to_string(cyclic), std::to_string(unsupported),
                                    std::to_string(numerically_supported)});
}

void ProofPlan::refresh_id() { id = semantic::deterministic_id("proof_plan", identity_canonical()); }
std::string ProofPlan::identity_canonical() const {
  std::vector<std::string> obligation_values;
  for (const auto& obligation : obligations)
    obligation_values.push_back(list("obligation_identity", {obligation.id, obligation.label, obligation.target.canonical()}));
  std::vector<std::string> node_values;
  for (const auto& node : nodes)
    node_values.push_back(list("node_identity", {to_string(node.kind), node.obligation_id, node.rule_id,
                                                 node.certificate_id, node.context_id, node.regime_id, node.label}));
  std::vector<std::string> edge_values;
  for (const auto& edge : edges)
    edge_values.push_back(list("edge_identity", {edge.source_id, edge.target_id, to_string(edge.kind), edge.branch_id,
                                                 edge.context_id, edge.regime_id}));
  return list("proof_plan_identity", {target.canonical(), structural_candidate_id, context.canonical(), regime.canonical(),
                                       scope.canonical(), to_string(required_evidence), provenance.canonical(),
                                       list("obligations", obligation_values), list("nodes", node_values),
                                       list("edges", edge_values), list("roots", root_obligation_ids)});
}
std::string ProofPlan::canonical() const {
  std::vector<std::string> obligations_value;
  for (const auto& obligation : obligations)
    obligations_value.push_back(obligation.canonical() + obligation.required_evidence + semantic::to_string(obligation.status));
  std::vector<std::string> node_values;
  for (const auto& node : nodes) node_values.push_back(node.canonical());
  std::vector<std::string> edge_values;
  for (const auto& edge : edges) edge_values.push_back(edge.canonical());
  std::vector<std::string> cycle_values;
  for (const auto& cycle : cycles) cycle_values.push_back(list("cycle", cycle));
  return list("proof_plan", {id, target.canonical(), structural_candidate_id, context.canonical(), regime.canonical(),
                              scope.canonical(), to_string(required_evidence), to_string(status), status_reason,
                              list("roots", root_obligation_ids), list("obligations", obligations_value),
                              list("nodes", node_values), list("edges", edge_values), list("cycles", cycle_values),
                              accounting.canonical(), list("unresolved", unresolved_obligation_ids)});
}

ProofPlan ProofPlanner::plan(const reasoning::GoalSearchResult& search, std::size_t solution_index,
                             const Theory& theory, const Context& context,
                             const std::vector<ProofRule>& rules,
                             const std::vector<ProofCertificate>& certificates,
                             ProofPlanningOptions options) const {
  ProofPlan plan;
  if (solution_index >= search.solutions.size()) {
    initialize_plan(plan, search.target, theory, context, options, nullptr);
    plan.status = ProofPlanStatus::InvalidDerivation;
    plan.status_reason = "requested Layer-17 solution index does not exist";
    plan.refresh_id();
    return plan;
  }
  const auto& candidate = search.solutions[solution_index];
  initialize_plan(plan, candidate.target, theory, context, options, &candidate);
  plan.scope = candidate.scope;
  PlannerImpl impl(plan, theory, context, rules, certificates, options);
  impl.set_structural_candidate(&candidate);
  impl.add_structural_snapshot(search, candidate);
  impl.initialize_candidate_root(&candidate);
  impl.add_lineage_obligations(search, candidate);
  impl.add_candidate_conditions(candidate);
  impl.mark_missing_lineage_rules();
  impl.finalize();
  finalize_plan_id(plan);
  return plan;
}

ProofPlan ProofPlanner::plan(const reasoning::SolutionCandidate& candidate, const Theory& theory, const Context& context,
                             const std::vector<ProofRule>& rules, const std::vector<ProofCertificate>& certificates,
                             ProofPlanningOptions options) const {
  ProofPlan plan;
  initialize_plan(plan, candidate.target, theory, context, options, &candidate);
  plan.scope = candidate.scope;
  PlannerImpl impl(plan, theory, context, rules, certificates, options);
  impl.set_structural_candidate(&candidate);
  impl.initialize_candidate_root(&candidate);
  impl.add_candidate_conditions(candidate);
  impl.finalize();
  finalize_plan_id(plan);
  return plan;
}

ProofPlan ProofPlanner::plan(const Judgment& target, const Theory& theory, const Context& context,
                             const std::vector<ProofRule>& rules, const std::vector<ProofCertificate>& certificates,
                             ProofPlanningOptions options) const {
  ProofPlan plan;
  initialize_plan(plan, target, theory, context, options, nullptr);
  PlannerImpl impl(plan, theory, context, rules, certificates, options);
  impl.initialize_direct_root(plan.target);
  impl.finalize();
  finalize_plan_id(plan);
  return plan;
}

ProofPlan ProofPlanner::replay(const ProofPlan& previous, const Theory& theory, const Context& context,
                               const std::vector<ProofRule>& rules, const std::vector<ProofCertificate>& certificates,
                               ProofPlanningOptions options) const {
  ProofPlan replayed = previous;
  replayed.context = context;
  replayed.regime = replayed.target.regime;
  replayed.required_evidence = options.required_evidence;
  PlannerImpl impl(replayed, theory, context, rules, certificates, options);
  impl.replay_statuses(previous);
  impl.finalize();
  finalize_plan_id(replayed);
  return replayed;
}

