Theory benchmark_theory(const std::vector<std::tuple<std::string, std::string, std::string>>& operators) {
  Theory theory;
  theory.version = "layer17-controlled-theory-v1";
  theory.provenance = "layer17-benchmark-fixture";
  for (const auto& [id, domain, codomain] : operators) {
    OperatorDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.domain = TypeRef::named(domain);
    declaration.codomain = TypeRef::named(codomain);
    declaration.provenance = "layer17-controlled-fixture";
    theory.add_operator(std::move(declaration));
  }
  theory.refresh_id();
  return theory;
}

Context benchmark_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

GoalSearchScope benchmark_scope(const Theory& theory, const Context& context, std::size_t forward_depth,
                                std::size_t backward_depth, std::size_t budget = 0) {
  GoalSearchScope scope;
  scope.quotient_scope.theory_id = theory.id;
  scope.quotient_scope.theory_version = theory.version;
  scope.quotient_scope.grammar_id = scope.forward_grammar_id;
  scope.quotient_scope.allowed_construction_kinds = {"atom", "composition"};
  scope.quotient_scope.max_depth = forward_depth;
  scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  scope.quotient_scope.context_id = context.id;
  scope.quotient_scope.regime = context.active_regime;
  scope.quotient_scope.deterministic_seed = 17;
  scope.forward_grammar_id = "layer17-forward-composition-v1";
  scope.backward_rule_set_id = "layer17-controlled-rules-v1";
  scope.max_forward_depth = forward_depth;
  scope.max_backward_depth = backward_depth;
  scope.candidate_budget = budget;
  scope.quotient_scope.candidate_budget = budget;
  scope.refresh_id();
  return scope;
}

std::vector<GoalRule> composition_rules(const Theory& theory, const Context& context) {
  std::vector<GoalRule> result;
  std::vector<std::pair<TypeRef, TypeRef>> operator_types;
  for (const auto& [_, declaration] : theory.operators) {
    if (declaration.indexed() || !declaration.parameter_names.empty()) continue;
    const auto pair = std::make_pair(declaration.domain, declaration.codomain);
    if (std::none_of(operator_types.begin(), operator_types.end(), [&](const auto& existing) {
          return existing.first == pair.first && existing.second == pair.second;
        }))
      operator_types.push_back(pair);
  }
  bool added = true;
  while (added) {
    added = false;
    const auto snapshot = operator_types;
    for (const auto& outer : snapshot) {
      for (const auto& inner : snapshot) {
        if (outer.first != inner.second) continue;
        const auto composed = std::make_pair(inner.first, outer.second);
        if (std::none_of(operator_types.begin(), operator_types.end(), [&](const auto& existing) {
              return existing.first == composed.first && existing.second == composed.second;
            })) {
          operator_types.push_back(composed);
          added = true;
        }
      }
    }
  }
  std::size_t ordinal = 0;
  for (const auto& outer_declaration : operator_types) {
    for (const auto& inner_declaration : operator_types) {
      if (outer_declaration.first != inner_declaration.second) continue;
      GoalRule rule;
      rule.name = "defined-composition-decomposition-" + std::to_string(ordinal++);
      rule.direction = RuleDirection::Backward;
      rule.soundness = RuleSoundness::SufficientPrecondition;
      rule.pattern_context = context;
      rule.pattern_context.id.clear();
      VariableDeclaration outer{"var.outer." + std::to_string(ordinal), "outer",
                               TypeRef::operator_type(outer_declaration.first, outer_declaration.second)};
      VariableDeclaration inner{"var.inner." + std::to_string(ordinal), "inner",
                               TypeRef::operator_type(inner_declaration.first, inner_declaration.second)};
      rule.pattern_context.variables = {outer, inner};
      rule.pattern_context.refresh_id();
      const auto outer_expression = Expression::variable(outer.id, outer.type);
      const auto inner_expression = Expression::variable(inner.id, inner.type);
      rule.conclusion = definedness(rule.pattern_context, Expression::composition(outer_expression, inner_expression));
      rule.conclusion.context_id.clear();
      rule.conclusion.regime = context.active_regime;
      rule.conclusion.refresh_id();
      rule.premises = {definedness(rule.pattern_context, outer_expression), definedness(rule.pattern_context, inner_expression)};
      for (auto& premise : rule.premises) {
        premise.context_id.clear();
        premise.regime = context.active_regime;
        premise.refresh_id();
      }
      rule.provenance.entries.push_back({"layer17.rule.defined-composition", "layer17", theory.version,
                                         "explicit typed composition precondition rule for the recorded type pair"});
      rule.refresh_id();
      result.push_back(std::move(rule));
    }
  }
  return result;
}

Problem base_problem(Theory theory, Context context, Judgment target, std::size_t forward_depth = 1,
                     std::size_t backward_depth = 4, std::size_t budget = 0) {
  Problem problem;
  problem.theory = std::move(theory);
  problem.context = std::move(context);
  problem.target = std::move(target);
  problem.scope = benchmark_scope(problem.theory, problem.context, forward_depth, backward_depth, budget);
  problem.refresh_id();
  return problem;
}

GoalBenchmarkCase positive_composition_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Vector"}, {"op.B", "Vector", "Scalar"}});
  auto context = benchmark_context();
  auto target = definedness(context, Expression::composition(Expression::operator_reference("op.B"),
                                                             Expression::operator_reference("op.A")),
                            context.active_regime);
  auto problem = base_problem(theory, context, target, 1, 3);
  problem.rules = composition_rules(problem.theory, problem.context);
  problem.refresh_id();
  return {"positive.composition", "solvable_composition", std::move(problem)};
}

GoalBenchmarkCase positive_identity_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Scalar"}, {"op.B", "Scalar", "Scalar"}});
  auto context = benchmark_context();
  Judgment fact;
  fact.kind = JudgmentKind::Equality;
  fact.context_id = context.id;
  fact.regime = context.active_regime;
  fact.operands = {Expression::operator_reference("op.A"), Expression::operator_reference("op.B")};
  fact.rewrite_direction = RewriteDirection::Both;
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.refresh_id();
  theory.add_fact(fact);
  theory.refresh_id();
  auto problem = base_problem(theory, context, fact, 0, 1);
  problem.refresh_id();
  return {"positive.identity", "trusted_equality_goal", std::move(problem)};
}

GoalBenchmarkCase positive_indexed_case() {
  Theory theory;
  theory.version = "layer17-indexed-theory-v1";
  OperatorDeclaration derivative;
  derivative.id = "op.d";
  derivative.name = "d";
  derivative.index_parameters = {"k"};
  derivative.domain = TypeRef::indexed("Form", {TypeArgument::index("k")});
  derivative.codomain = TypeRef::indexed("Form", {TypeArgument::index("k", 1)});
  theory.add_operator(derivative);
  theory.refresh_id();
  auto context = benchmark_context();
  const auto d_k = Expression::indexed_operator_reference("op.d", {IndexTerm::variable("k")});
  const auto d_k1 = Expression::indexed_operator_reference("op.d", {IndexTerm::variable("k", 1)});
  auto target = definedness(context, Expression::composition(d_k1, d_k), context.active_regime);
  auto problem = base_problem(theory, context, target, 1, 3);
  problem.forward_seed_constructions = {make_construction("atom", 0, 0, d_k), make_construction("atom", 0, 1, d_k1)};
  problem.rules = composition_rules(problem.theory, problem.context);
  problem.refresh_id();
  return {"positive.indexed", "indexed_family", std::move(problem)};
}

GoalBenchmarkCase positive_multistep_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Vector"}, {"op.B", "Vector", "Matrix"}, {"op.C", "Matrix", "Scalar"}});
  auto context = benchmark_context();
  const auto inner = Expression::composition(Expression::operator_reference("op.B"), Expression::operator_reference("op.A"));
  auto target = definedness(context, Expression::composition(Expression::operator_reference("op.C"), inner), context.active_regime);
  auto problem = base_problem(theory, context, target, 1, 4);
  problem.rules = composition_rules(problem.theory, problem.context);
  problem.refresh_id();
  return {"positive.multistep", "multi_step_goal", std::move(problem)};
}

GoalBenchmarkCase positive_multiple_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Scalar"}, {"op.B", "Scalar", "Scalar"},
                                  {"op.C", "Scalar", "Scalar"}});
  auto context = benchmark_context();
  VariableDeclaration candidate{"var.f", "f", TypeRef::operator_type(TypeRef::named("Scalar"), TypeRef::named("Scalar"))};
  context.variables.push_back(candidate);
  context.refresh_id();
  auto target = definedness(context, Expression::variable(candidate.id, candidate.type), context.active_regime);
  auto problem = base_problem(theory, context, target, 0, 1);
  problem.refresh_id();
  return {"positive.multiple", "multiple_structural_solutions", std::move(problem)};
}

GoalBenchmarkCase negative_impossible_type_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Vector"}, {"op.B", "Scalar", "Scalar"}});
  auto context = benchmark_context();
  auto problem = base_problem(theory, context,
                              definedness(context, Expression::composition(Expression::operator_reference("op.B"),
                                                                            Expression::operator_reference("op.A")),
                                          context.active_regime));
  problem.refresh_id();
  return {"negative.impossible-type", "invalid_type", std::move(problem)};
}

GoalBenchmarkCase negative_regime_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Scalar"}});
  auto context = benchmark_context();
  context.active_regime.constraints = {{ConstraintKind::Geometry, ConstraintRelation::Equals, "geometry", "euclidean"}};
  context.active_regime.refresh_id();
  context.refresh_id();
  auto target = definedness(context, Expression::operator_reference("op.A"), context.active_regime);
  target.regime.constraints = {{ConstraintKind::Geometry, ConstraintRelation::Equals, "geometry", "curved"}};
  target.regime.refresh_id();
  auto problem = base_problem(theory, context, target, 0, 1);
  problem.refresh_id();
  return {"negative.incompatible-regime", "invalid_regime", std::move(problem)};
}

GoalBenchmarkCase negative_missing_prerequisite_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Vector"}, {"op.B", "Vector", "Scalar"}});
  auto context = benchmark_context();
  auto target = definedness(context, Expression::composition(Expression::operator_reference("op.B"),
                                                             Expression::operator_reference("op.A")),
                            context.active_regime);
  auto problem = base_problem(theory, context, target, 0, 3);
  problem.forward_seed_constructions = {make_construction("atom", 0, 0, Expression::operator_reference("op.A"))};
  problem.rules = composition_rules(problem.theory, problem.context);
  problem.refresh_id();
  return {"negative.missing-prerequisite", "no_solution_relative", std::move(problem)};
}

GoalBenchmarkCase negative_under_specified_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Scalar"}});
  auto context = benchmark_context();
  auto problem = base_problem(theory, context, definedness(context, Expression::literal("unknown", TypeRef::unknown()),
                                                          context.active_regime), 0, 1);
  problem.refresh_id();
  return {"negative.under-specified", "under_specified", std::move(problem)};
}

GoalBenchmarkCase negative_near_match_case() {
  auto theory = benchmark_theory({{"op.A", "Scalar", "Scalar"}, {"op.B", "Scalar", "Scalar"}});
  auto context = benchmark_context();
  Judgment approximation;
  approximation.kind = JudgmentKind::Approximation;
  approximation.context_id = context.id;
  approximation.regime = context.active_regime;
  approximation.operands = {Expression::operator_reference("op.A"), Expression::operator_reference("op.B")};
  approximation.status = EpistemicStatus::Observation;
  approximation.refresh_id();
  theory.add_fact(approximation);
  theory.refresh_id();
  Judgment target = approximation;
  target.kind = JudgmentKind::Equality;
  target.rewrite_direction = RewriteDirection::Both;
  target.status = EpistemicStatus::Conjecture;
  target.refresh_id();
  auto problem = base_problem(theory, context, target, 0, 1);
  problem.refresh_id();
  return {"negative.near-match", "approximation_not_equality", std::move(problem)};
}



