proof::ProofPlan single_obligation_plan(const Judgment& target, const Theory& theory, const Context& context,
                                        proof::EvidenceLevel required) {
  proof::ProofPlan plan;
  plan.target = target;
  plan.context = context;
  plan.regime = target.regime;
  plan.required_evidence = required;
  plan.provenance.entries.push_back({"layer19-fixture", "layer19", theory.version, "controlled verification fixture"});
  ProofObligation obligation;
  obligation.label = "controlled Layer-19 target obligation";
  obligation.target = target;
  obligation.context = context;
  obligation.regime = target.regime;
  obligation.required_evidence = proof::to_string(required);
  obligation.refresh_id();
  plan.root_obligation_ids = {obligation.id};
  plan.obligations = {obligation};
  proof::ProofPlanNode node;
  node.kind = proof::ProofNodeKind::Obligation;
  node.obligation_id = obligation.id;
  node.context_id = context.id;
  node.regime_id = target.regime.id;
  node.label = obligation.label;
  node.refresh_id();
  plan.nodes = {node};
  plan.accounting.generated_obligations = plan.accounting.unique_obligations = 1;
  plan.accounting.open = 1;
  plan.refresh_id();
  return plan;
}

Context fixture_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

Theory fixture_theory() {
  Theory theory;
  theory.version = "layer19-controlled-theory-v1";
  theory.provenance = "layer19-controlled-fixture";
  theory.add_operator({"op.A", "A", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Scalar"), {}, {}, "layer19"});
  theory.add_operator({"op.B", "B", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Scalar"), {}, {}, "layer19"});
  theory.add_operator({"op.gradient", "gradient", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Vector"), {}, {}, "layer19"});
  theory.add_operator({"op.divergence", "divergence", semantic::TypeRef::named("Vector"), semantic::TypeRef::named("Scalar"), {}, {}, "layer19"});
  theory.add_operator({"op.laplacian", "laplacian", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Scalar"), {}, {}, "layer19"});
  theory.refresh_id();
  return theory;
}

Judgment definedness(const Context& context, const ExpressionPtr& expression) {
  Judgment target;
  target.kind = JudgmentKind::Definedness;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.operands = {expression};
  target.status = EpistemicStatus::Unresolved;
  target.refresh_id();
  return target;
}

Judgment equality(const Context& context, ExpressionPtr left, ExpressionPtr right) {
  Judgment target;
  target.kind = JudgmentKind::Equality;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.operands = {std::move(left), std::move(right)};
  target.rewrite_direction = semantic::RewriteDirection::Both;
  target.status = EpistemicStatus::Unresolved;
  target.refresh_id();
  return target;
}

std::pair<Theory, Judgment> rewrite_fixture() {
  auto theory = fixture_theory();
  const auto context = fixture_context();
  auto rule_judgment = equality(context, Expression::operator_reference("op.A"), Expression::operator_reference("op.B"));
  rule_judgment.status = EpistemicStatus::SymbolicVerification;
  rule_judgment.provenance.entries.push_back({"layer19.exact.rule", "trusted-rewrite", theory.version, "controlled exact rule"});
  semantic::Evidence evidence;
  evidence.type = "symbolic_derivation";
  evidence.checker = "layer19-fixture";
  evidence.version = theory.version;
  evidence.result = "trusted rewrite";
  evidence.refresh_id();
  rule_judgment.evidence.push_back(evidence);
  rule_judgment.refresh_id();
  semantic::RewriteRule rule;
  rule.judgment = rule_judgment;
  rule.direction = semantic::RewriteDirection::Forward;
  rule.provenance = rule_judgment.provenance;
  std::string reason;
  theory.add_rewrite_rule(rule, context, &reason);
  theory.refresh_id();
  return {theory, equality(context, Expression::operator_reference("op.A"), Expression::operator_reference("op.B"))};
}

Layer19BenchmarkOutcome make_outcome(std::string id, std::string category, VerificationReport report) {
  return {std::move(id), std::move(category), std::move(report)};
}

std::string open_discovery_snapshot() {
  research::CampaignConfig config;
  config.campaign_id = "layer19-firewall-open-discovery";
  config.atlas_snapshot = "layer19-firewall-atlas";
  config.mode = research::CampaignMode::StructuralExploration;
  config.budget = {1, 4, 0, 10000};
  config.max_candidate_leads = 8;
  config.enable_numerical_verification = false;
  config.run_numeric_diagnostics = false;
  const auto report = research::ResearchOrchestrator{}.run(atlas::make_vector_calculus_seed(), config);
  return research::ResearchOrchestrator{}.report_json(report);
}


