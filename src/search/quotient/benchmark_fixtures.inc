namespace {

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

Theory benchmark_theory() {
  Theory theory;
  theory.version = "layer16-benchmark-v1";
  theory.provenance = "layer16-benchmark";
  theory.add_operator({"op.A", "A", TypeRef::named("Scalar"), TypeRef::named("Scalar"), {}, {}, "benchmark"});
  theory.add_operator({"op.B", "B", TypeRef::named("Scalar"), TypeRef::named("Scalar"), {}, {}, "benchmark"});
  theory.add_operator({"op.C", "C", TypeRef::named("Scalar"), TypeRef::named("Scalar"), {}, {}, "benchmark"});
  theory.add_operator({"op.D", "D", TypeRef::named("Scalar"), TypeRef::named("Scalar"), {}, {}, "benchmark"});
  theory.add_operator({"op.E", "E", TypeRef::named("Scalar"), TypeRef::named("Scalar"), {}, {}, "benchmark"});
  theory.add_operator({"op.bad", "bad", TypeRef::named("Vector"), TypeRef::named("Scalar"), {}, {}, "benchmark"});
  theory.refresh_id();
  return theory;
}

Judgment trusted_equality(const Context& context, ExpressionPtr left, ExpressionPtr right) {
  Judgment judgment;
  judgment.kind = JudgmentKind::Equality;
  judgment.context_id = context.id;
  judgment.regime = context.active_regime;
  judgment.operands = {std::move(left), std::move(right)};
  judgment.rewrite_direction = RewriteDirection::Both;
  judgment.status = EpistemicStatus::StructuralDerivation;
  judgment.refresh_id();
  return judgment;
}

Judgment trusted_equivalence(const Context& context, ExpressionPtr left, ExpressionPtr right) {
  auto judgment = trusted_equality(context, std::move(left), std::move(right));
  judgment.kind = JudgmentKind::Equivalence;
  judgment.rewrite_direction = RewriteDirection::None;
  judgment.refresh_id();
  return judgment;
}

Construction construction(std::string rule, std::size_t depth, std::uint64_t ordinal, ExpressionPtr expression) {
  Construction result;
  result.grammar_rule = std::move(rule);
  result.depth = depth;
  result.ordinal = ordinal;
  result.expression = std::move(expression);
  result.refresh_id();
  return result;
}

SearchScope benchmark_scope(const Theory& theory, const Context& context, std::size_t candidate_budget = 0,
                            std::size_t frontier_budget = 0) {
  SearchScope scope;
  scope.theory_id = theory.id;
  scope.theory_version = theory.version;
  scope.grammar_id = "layer16-reference-grammar-v1";
  scope.allowed_construction_kinds = {"atom", "composition"};
  scope.max_depth = 2;
  scope.candidate_budget = candidate_budget;
  scope.frontier_budget = frontier_budget;
  scope.equivalence_theory_id = "trusted-equality-equivalence-v1";
  scope.context_id = context.id;
  scope.regime = context.active_regime;
  scope.deterministic_seed = 16;
  scope.refresh_id();
  return scope;
}

}  // namespace

FiniteBenchmarkReport run_finite_reference_benchmark() {
  const auto theory_base = benchmark_theory();
  const auto context = empty_context();
  auto theory = theory_base;
  theory.add_fact(trusted_equality(context, Expression::operator_reference("op.A"), Expression::operator_reference("op.B")));
  theory.refresh_id();
  const auto a = Expression::operator_reference("op.A");
  const auto b = Expression::operator_reference("op.B");
  const auto bad = Expression::composition(Expression::operator_reference("op.bad"), Expression::operator_reference("op.A"));
  std::vector<Construction> constructions;
  constructions.push_back(construction("atom", 0, 0, a));
  constructions.push_back(construction("atom", 0, 0, a));
  constructions.push_back(construction("atom", 0, 1, b));
  constructions.push_back(construction("composition", 1, 2, bad));
  const auto scope = benchmark_scope(theory, context);
  const auto exhaustive = QuotientSearchEngine{}.run(theory, context, scope, constructions);
  const auto budgeted_scope = benchmark_scope(theory, context, 2);
  const auto budgeted = QuotientSearchEngine{}.run(theory, context, budgeted_scope, constructions);
  return {exhaustive, budgeted, constructions.size(), 1};
}

SyntheticBenchmarkReport run_synthetic_stream_benchmark(std::size_t raw_constructions) {
  const auto context = empty_context();
  auto theory = benchmark_theory();
  theory.add_fact(trusted_equality(context, Expression::operator_reference("op.A"), Expression::operator_reference("op.B")));
  theory.add_fact(trusted_equality(context, Expression::operator_reference("op.E"), Expression::operator_reference("op.E")));
  theory.refresh_id();
  SymmetryRule symmetry;
  symmetry.name = "C_to_D_explicit_symmetry";
  symmetry.domain = "Scalar->Scalar";
  symmetry.context_id = context.id;
  symmetry.regime = context.active_regime;
  symmetry.source = Expression::operator_reference("op.C");
  symmetry.target = Expression::operator_reference("op.D");
  symmetry.certificate = trusted_equivalence(context, symmetry.source, symmetry.target);
  symmetry.refresh_id();

  const auto expression_a = Expression::operator_reference("op.A");
  const auto expression_b = Expression::operator_reference("op.B");
  const auto expression_c = Expression::operator_reference("op.C");
  const auto expression_d = Expression::operator_reference("op.D");
  const auto expression_e = Expression::operator_reference("op.E");
  const auto expression_unknown = Expression::operator_reference("op.unknown");
  const auto expression_bad = Expression::composition(Expression::operator_reference("op.bad"), expression_a);
  const auto expression_literal = Expression::literal("unknown", TypeRef::unknown());
  const auto expression_stream = Expression::literal("stream", TypeRef::named("Scalar"));
  const auto known_proposition = trusted_equality(context, expression_e, expression_e);

  const auto stream_construction = [](std::string rule, std::size_t depth, std::string identity,
                                       ExpressionPtr expression, std::optional<Judgment> proposition = std::nullopt) {
    Construction result;
    result.grammar_rule = std::move(rule);
    result.depth = depth;
    result.ordinal = 0;
    result.expression = std::move(expression);
    result.proposition = std::move(proposition);
    result.id = semantic::deterministic_id("synthetic_construction", identity);
    return result;
  };

  std::size_t ordinal = 0;
  ConstructionSource source = [&, ordinal]() mutable -> std::optional<Construction> {
    if (ordinal >= raw_constructions) return std::nullopt;
    const auto index = ordinal++;
    const auto bucket = index % 1000;
    Construction result;
    if (bucket == 0) result = stream_construction("atom", 0, "exact", expression_a);
    if (bucket == 1) result = stream_construction("atom", 0, std::to_string(index), expression_a);
    if (bucket == 2) result = stream_construction("atom", 0, std::to_string(index), expression_b);
    if (bucket == 3) result = stream_construction("atom", 0, std::to_string(index), expression_c);
    if (bucket == 4) result = stream_construction("composition", 1, std::to_string(index), expression_bad);
    if (bucket == 5) result = stream_construction("atom", 0, std::to_string(index), expression_unknown);
    if (bucket == 6) {
      result = stream_construction("known", 0, std::to_string(index), expression_e, known_proposition);
    }
    if (bucket == 7) result = stream_construction("atom", 0, std::to_string(index), expression_d);
    if (bucket == 8) result = stream_construction("literal", 0, std::to_string(index), expression_literal);
    if (bucket >= 9) result = stream_construction("literal", 0, std::to_string(index), expression_stream);
    return result;
  };
  SearchScope scope = benchmark_scope(theory, context, 0, 64);
  scope.grammar_id = "layer16-synthetic-stream-v1";
  scope.allowed_construction_kinds = {"atom", "composition", "known", "literal"};
  scope.refresh_id();
  QuotientSearchOptions options;
  options.retain_ledger_records = false;
  options.retain_member_records = false;
  options.sample_limit = 0;
  return {raw_constructions, QuotientSearchEngine{}.run(theory, context, scope, std::move(source), {symmetry}, options)};
}

std::vector<ScalingBenchmarkRun> run_atlas_scaling_benchmark(const atlas::Atlas& atlas,
                                                              const std::vector<std::size_t>& sizes) {
  const auto migration = semantic::AtlasTheoryAdapter{}.migrate(atlas);
  std::vector<ScalingBenchmarkRun> result;
  const auto all = atlas.all();
  for (const auto size : sizes) {
    if (size == 0 || size > all.size()) continue;
    Theory theory;
    theory.version = "layer16-atlas-scaling-v1";
    theory.provenance = "layer16-atlas-scaling";
    std::vector<ExpressionPtr> references;
    references.reserve(size);
    for (std::size_t index = 0; index < size; ++index) {
      const auto* declaration = migration.theory.find_operator(all[index]->id);
      if (!declaration) continue;
      theory.add_operator(*declaration);
      references.push_back(Expression::operator_reference(all[index]->id));
    }
    theory.refresh_id();
    const auto context = empty_context();
    SearchScope scope = benchmark_scope(theory, context);
    scope.grammar_id = "layer16-atlas-pair-composition-v1";
    scope.allowed_construction_kinds = {"composition"};
    scope.refresh_id();
    std::size_t outer = 0;
    std::size_t inner = 0;
    ConstructionSource source = [&, outer, inner]() mutable -> std::optional<Construction> {
      if (outer >= references.size()) return std::nullopt;
      const auto expression = Expression::composition(references[outer], references[inner]);
      auto result = construction("composition", 1, outer * references.size() + inner, expression);
      ++inner;
      if (inner >= references.size()) { inner = 0; ++outer; }
      return result;
    };
    result.push_back({size, QuotientSearchEngine{}.run(theory, context, scope, std::move(source))});
  }
  return result;
}

Layer16BenchmarkReport run_layer16_benchmarks(const atlas::Atlas& atlas) {
  return {run_finite_reference_benchmark(), run_synthetic_stream_benchmark(), run_atlas_scaling_benchmark(atlas)};
}
