namespace {

Context benchmark_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

Theory benchmark_theory() {
  Theory theory;
  theory.version = "layer18-controlled-theory-v1";
  theory.provenance = "layer18-benchmark-fixture";
  theory.add_operator({"op.A", "A", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Scalar"), {}, {},
                       "layer18-fixture"});
  theory.add_operator({"op.B", "B", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Scalar"), {}, {},
                       "layer18-fixture"});
  theory.add_operator({"op.C", "C", semantic::TypeRef::named("Scalar"), semantic::TypeRef::named("Scalar"), {}, {},
                       "layer18-fixture"});
  theory.refresh_id();
  return theory;
}

Judgment benchmark_definedness(const Context& context, const std::string& operator_id) {
  Judgment target;
  target.kind = semantic::JudgmentKind::Definedness;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.operands = {semantic::Expression::operator_reference(operator_id)};
  target.status = EpistemicStatus::StructuralCandidate;
  target.refresh_id();
  return target;
}

reasoning::GoalSearchScope benchmark_scope(const Theory& theory, const Context& context) {
  reasoning::GoalSearchScope scope;
  scope.quotient_scope.theory_id = theory.id;
  scope.quotient_scope.theory_version = theory.version;
  scope.quotient_scope.grammar_id = "layer18-proof-fixture-grammar-v1";
  scope.quotient_scope.allowed_construction_kinds = {"atom", "composition"};
  scope.quotient_scope.max_depth = 1;
  scope.quotient_scope.equivalence_theory_id = "layer16-proof-fixture-equivalence-v1";
  scope.quotient_scope.context_id = context.id;
  scope.quotient_scope.regime = context.active_regime;
  scope.quotient_scope.deterministic_seed = 18;
  scope.forward_grammar_id = "layer18-proof-fixture-grammar-v1";
  scope.backward_rule_set_id = "layer18-proof-fixture-rules-v1";
  scope.max_forward_depth = 1;
  scope.max_backward_depth = 2;
  scope.refresh_id();
  return scope;
}

reasoning::SolutionCandidate benchmark_candidate(const Theory& theory, const Context& context,
                                                 const Judgment& target, const std::string& tag) {
  reasoning::SolutionCandidate candidate;
  candidate.target = target;
  candidate.context_id = context.id;
  candidate.regime = context.active_regime;
  candidate.scope = benchmark_scope(theory, context);
  candidate.status = EpistemicStatus::StructuralCandidate;
  candidate.complete = true;
  candidate.forward_lineage = {tag + ".forward"};
  candidate.backward_lineage = {tag + ".backward"};
  candidate.refresh_id();
  return candidate;
}

ProofRule benchmark_rule(const Context& context, const std::string& conclusion_id, const std::string& premise_id,
                         bool proof_safe = true) {
  ProofRule rule;
  rule.name = "explicit prerequisite " + conclusion_id + " from " + premise_id;
  rule.pattern_context = context;
  rule.conclusion = benchmark_definedness(context, conclusion_id);
  rule.premises = {benchmark_definedness(context, premise_id)};
  rule.regime = context.active_regime;
  rule.provenance = provenance_one("layer18.rule." + conclusion_id, "layer18-proof-rule", "layer18-controlled-theory-v1",
                                   "explicit AND prerequisite fixture");
  rule.proof_safe = proof_safe;
  rule.refresh_id();
  return rule;
}

ProofRule shared_rule(const Context& context, const std::string& name, const std::string& premise_id) {
  auto rule = benchmark_rule(context, "op.C", premise_id);
  rule.name = name;
  rule.refresh_id();
  return rule;
}

ProofPlan plan_direct(const Judgment& target, const Theory& theory, const Context& context,
                      const std::vector<ProofRule>& rules = {}, EvidenceLevel level = EvidenceLevel::Structural) {
  ProofPlanningOptions options;
  options.required_evidence = level;
  return ProofPlanner{}.plan(target, theory, context, rules, {}, options);
}

ProofPlan plan_candidate(const reasoning::SolutionCandidate& candidate, const Theory& theory, const Context& context,
                         const std::vector<ProofRule>& rules = {}, EvidenceLevel level = EvidenceLevel::Structural) {
  ProofPlanningOptions options;
  options.required_evidence = level;
  return ProofPlanner{}.plan(candidate, theory, context, rules, {}, options);
}

Layer18BenchmarkOutcome outcome(std::string id, std::string category, ProofPlan plan) {
  return {std::move(id), std::move(category), std::move(plan)};
}

ProofPlan trusted_fact_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  target.status = EpistemicStatus::Unresolved;
  target.refresh_id();
  auto fact = target;
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.provenance = provenance_one("fixture.fact.op.A", "layer18-trusted-fact", theory.version, "typed operator declaration");
  fact.evidence = {evidence_one("type_checked", "layer18-fixture", theory.version, "valid")};
  theory.add_fact(fact);
  theory.refresh_id();
  return plan_direct(target, theory, context, {}, EvidenceLevel::TrustedFact);
}

ProofPlan open_obligation_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.B");
  auto candidate = benchmark_candidate(theory, context, target, "open");
  return plan_candidate(candidate, theory, context, {benchmark_rule(context, "op.B", "op.A")});
}

ProofPlan unknown_regime_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  context.active_regime.constraints = {{semantic::ConstraintKind::Regularity, semantic::ConstraintRelation::AtLeast,
                                        "regularity", "1"}};
  context.active_regime.refresh_id();
  context.refresh_id();
  auto target = benchmark_definedness(context, "op.A");
  target.regime.constraints = {{semantic::ConstraintKind::Regularity, semantic::ConstraintRelation::AtMost,
                                "regularity", "1"}};
  target.regime.refresh_id();
  target.refresh_id();
  return plan_direct(target, theory, context);
}

ProofPlan falsified_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  target.status = EpistemicStatus::Falsified;
  target.refresh_id();
  return plan_direct(target, theory, context);
}

ProofPlan contradicted_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  context.active_regime.constraints = {{semantic::ConstraintKind::Geometry, semantic::ConstraintRelation::Equals,
                                        "geometry", "euclidean"}};
  context.active_regime.refresh_id();
  context.refresh_id();
  auto target = benchmark_definedness(context, "op.A");
  target.regime.constraints = {{semantic::ConstraintKind::Geometry, semantic::ConstraintRelation::Equals,
                                "geometry", "curved"}};
  target.regime.refresh_id();
  target.refresh_id();
  return plan_direct(target, theory, context);
}

ProofPlan shared_dag_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.C");
  auto fact = benchmark_definedness(context, "op.A");
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.provenance = provenance_one("fixture.shared.op.A", "layer18-trusted-fact", theory.version, "shared premise");
  fact.evidence = {evidence_one("type_checked", "layer18-fixture", theory.version, "valid")};
  theory.add_fact(fact);
  theory.refresh_id();
  return plan_direct(target, theory, context,
                     {shared_rule(context, "branch-one", "op.A"), shared_rule(context, "branch-two", "op.A")},
                     EvidenceLevel::Structural);
}

ProofPlan cyclic_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  return plan_direct(target, theory, context,
                     {benchmark_rule(context, "op.A", "op.B"), benchmark_rule(context, "op.B", "op.A")});
}

ProofPlan indexed_case() {
  Theory theory;
  theory.version = "layer18-indexed-theory-v1";
  theory.provenance = "layer18-indexed-fixture";
  semantic::OperatorDeclaration derivative;
  derivative.id = "op.d";
  derivative.name = "d";
  derivative.index_parameters = {"k"};
  derivative.domain = semantic::TypeRef::indexed("Form", {semantic::TypeArgument::index("k")});
  derivative.codomain = semantic::TypeRef::indexed("Form", {semantic::TypeArgument::index("k", 1)});
  derivative.provenance = "layer18-indexed-fixture";
  theory.add_operator(derivative);
  theory.refresh_id();
  auto context = benchmark_context();
  const auto d_k = semantic::Expression::indexed_operator_reference("op.d", {semantic::IndexTerm::variable("k")});
  const auto d_k1 = semantic::Expression::indexed_operator_reference("op.d", {semantic::IndexTerm::variable("k", 1)});
  auto target = Judgment{};
  target.kind = semantic::JudgmentKind::Nilpotence;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.operands = {semantic::Expression::composition(d_k1, d_k),
                     semantic::Expression::zero(semantic::TypeRef::indexed("Form", {semantic::TypeArgument::index("k", 1)}))};
  target.relation_name = "d_(k+1) o d_k = 0";
  target.status = EpistemicStatus::Unresolved;
  target.refresh_id();
  auto fact = target;
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.provenance = provenance_one("fixture.nilpotence.d", "layer18-trusted-fact", theory.version,
                                   "indexed nilpotence judgment with adjacent index relation");
  fact.evidence = {evidence_one("symbolic_derivation", "layer18-fixture", theory.version, "indexed judgment recorded")};
  theory.add_fact(fact);
  theory.refresh_id();
  return plan_direct(target, theory, context, {}, EvidenceLevel::Symbolic);
}

ProofPlan analogy_control() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  auto analogy = target;
  analogy.kind = semantic::JudgmentKind::Analogy;
  analogy.operands = {semantic::Expression::operator_reference("op.A"), semantic::Expression::operator_reference("op.B")};
  analogy.status = EpistemicStatus::Observation;
  analogy.refresh_id();
  theory.add_fact(analogy);
  theory.refresh_id();
  return plan_direct(target, theory, context);
}

ProofPlan unknown_side_condition_control() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  target.side_conditions = {{semantic::ConstraintKind::Geometry, semantic::ConstraintRelation::Equals,
                             "geometry", "euclidean"}};
  target.refresh_id();
  return plan_direct(target, theory, context);
}

ProofPlan display_name_control() {
  auto theory = benchmark_theory();
  theory.operators.at("op.B").name = "A";
  theory.refresh_id();
  auto context = benchmark_context();
  auto fact = benchmark_definedness(context, "op.B");
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.provenance = provenance_one("fixture.display-name.op.B", "layer18-trusted-fact", theory.version, "different semantic id");
  fact.evidence = {evidence_one("type_checked", "layer18-fixture", theory.version, "valid")};
  theory.add_fact(fact);
  theory.refresh_id();
  return plan_direct(benchmark_definedness(context, "op.A"), theory, context);
}

ProofPlan numeric_formal_control() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  auto fact = target;
  fact.status = EpistemicStatus::NumericalSupport;
  fact.provenance = provenance_one("fixture.numeric", "numeric-fixture", theory.version, "not mathematical proof");
  fact.evidence = {evidence_one("numeric_certificate", "numeric-fixture", theory.version, "supported")};
  theory.add_fact(fact);
  theory.refresh_id();
  ProofPlanningOptions options;
  options.required_evidence = EvidenceLevel::Formal;
  return ProofPlanner{}.plan(target, theory, context, {}, {}, options);
}

ProofPlan numeric_support_only_case() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  auto fact = target;
  fact.status = EpistemicStatus::NumericalSupport;
  fact.provenance = provenance_one("fixture.numeric.support", "numeric-fixture", theory.version,
                                   "represented support only; no numerical experiment is run by Layer 18");
  fact.evidence = {evidence_one("numeric_certificate", "fixture", theory.version, "support-only")};
  theory.add_fact(fact);
  theory.refresh_id();
  ProofPlanningOptions options;
  options.required_evidence = EvidenceLevel::NumericalSupportOnly;
  return ProofPlanner{}.plan(target, theory, context, {}, {}, options);
}

ProofPlan missing_provenance_control() {
  auto theory = benchmark_theory();
  auto context = benchmark_context();
  auto target = benchmark_definedness(context, "op.A");
  auto fact = target;
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.evidence = {evidence_one("type_checked", "fixture", theory.version, "valid")};
  theory.add_fact(fact);
  theory.refresh_id();
  return plan_direct(target, theory, context, {}, EvidenceLevel::TrustedFact);
}

}  // namespace

