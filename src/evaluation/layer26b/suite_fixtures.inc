Problem make_problem(std::size_t number, const std::string& family, std::size_t depth, std::size_t budget,
                     bool opaque, bool positive, bool rich_path, bool ablated) {
  Theory theory;
  theory.version = "fresh-theory-v1";
  theory.provenance = "fresh-evaluation-fixture";
  Context context = empty_context();
  const std::string a = "fresh.space." + std::to_string(number) + ".a";
  const std::string b = "fresh.space." + std::to_string(number) + ".b";
  const std::string c = "fresh.space." + std::to_string(number) + ".c";
  const std::string d = "fresh.space." + std::to_string(number) + ".d";
  const auto p = op_id(number, "p", opaque);
  const auto qid = op_id(number, "q", opaque);
  const auto rid = op_id(number, "r", opaque);
  const auto sid = op_id(number, "s", opaque);
  const auto gid = op_id(number, "g", opaque);
  const auto xid = op_id(number, "x", opaque);
  const auto fid = op_id(number, "f", opaque);
  const auto negative_kind = family == "NEGATIVE" ? negative_variant(number) : std::string{};

  TypeRef target = op_type(a, c);
  if (family == "ADJOINT" || family == "INVERSE") target = op_type(b, a);
  if (family == "COMMUTATOR" || family == "CONJUGATION" || family == "INDEXED" || family == "RICH") target = op_type(a, a);
  if (family == "DEPTH3") target = op_type(a, "fresh.space." + std::to_string(number) + ".e");
  if (family == "NEGATIVE") target = op_type("fresh.space." + std::to_string(number) + ".x",
                                               "fresh.space." + std::to_string(number) + ".x");
  if (family == "UNSUPPORTED") target = op_type(a, b);
  if (negative_kind == "wrong-tensor-structure")
    target = TypeRef::indexed("Tensor", {TypeArgument::literal(a), TypeArgument::literal(b)});

  if (family == "COMPOSITION" || family == "ALTERNATIVE" || family == "RICH") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
    if (!ablated) add_operator(theory, qid, TypeRef::named(b), TypeRef::named(c));
    if (family == "ALTERNATIVE") add_operator(theory, op_id(number, "d", opaque), TypeRef::named(a), TypeRef::named(c));
  } else if (family == "ADJOINT" || family == "INVERSE") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
  } else if (family == "COMMUTATOR" || family == "RICH") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(a));
    add_operator(theory, qid, TypeRef::named(a), TypeRef::named(a));
  } else if (family == "CONJUGATION") {
    add_operator(theory, gid, TypeRef::named(a), TypeRef::named(a));
    add_operator(theory, xid, TypeRef::named(a), TypeRef::named(a));
  } else if (family == "INDEXED") {
    add_operator(theory, fid, TypeRef::named(a), TypeRef::named(a), true);
  } else if (family == "DEPTH3") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
    add_operator(theory, qid, TypeRef::named(b), TypeRef::named(c));
    add_operator(theory, rid, TypeRef::named(c), TypeRef::named(d));
    add_operator(theory, sid, TypeRef::named(d), TypeRef::named("fresh.space." + std::to_string(number) + ".e"));
  } else if (family == "NEGATIVE") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
    if (negative_kind == "wrong-index-offset") add_operator(theory, fid, TypeRef::named(a), TypeRef::named(a), true);
  } else if (family == "UNSUPPORTED") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(a));
  }

  if (!ablated) {
    if (family == "ADJOINT") {
      add_structure(context, a, "inner_product");
      add_structure(context, b, "inner_product");
    }
    if (family == "INVERSE" || family == "CONJUGATION") add_structure(context, p, "invertible");
    if (family == "COMMUTATOR" || family == "RICH") add_structure(context, a, "additive_linear_structure");
    if (negative_kind == "partial-semantic-fact") {
      Assumption partial;
      partial.predicate = "partial-preservation-observation";
      partial.legacy_text = "partial semantic fact intentionally not promoted to a theorem";
      partial.structure = MigrationClass::PartiallyStructured;
      partial.refresh_id();
      context.assumptions.push_back(std::move(partial));
    }
  }
  if (negative_kind == "regime-conflict") {
    context.active_regime.constraints.push_back(
        Constraint{ConstraintKind::Geometry, ConstraintRelation::Equals, "geometry", "incompatible-regime"});
    context.active_regime.refresh_id();
  }
  context.refresh_id();
  theory.refresh_id();

  VariableDeclaration variable;
  variable.id = "fresh.goal.variable";
  variable.name = "goal";
  variable.type = target;
  context.variables.push_back(variable);
  context.refresh_id();
  Judgment target_judgment;
  target_judgment.kind = JudgmentKind::Definedness;
  target_judgment.context_id = context.id;
  target_judgment.regime = context.active_regime;
  target_judgment.operands = {Expression::variable(variable.id, target)};
  target_judgment.status = EpistemicStatus::StructuralCandidate;
  if (rich_path) {
    target_judgment.kind = family == "RICH" ? JudgmentKind::GenericRelation : JudgmentKind::Definedness;
    target_judgment.relation_name = (family == "RICH" || family == "UNSUPPORTED") ? "preserves_property" : "adjoint_of";
  } else if (family == "ADJOINT") target_judgment.relation_name = "adjoint_of";
  else if (family == "INVERSE") { target_judgment.kind = JudgmentKind::InverseLaw; target_judgment.relation_name = "two_sided_inverse"; }
  else if (family == "COMMUTATOR") { target_judgment.kind = JudgmentKind::Commutation; target_judgment.relation_name = "commutator_form"; }
  else if (family == "CONJUGATION") target_judgment.relation_name = "conjugation_of";
  else if (family == "INDEXED") target_judgment.relation_name = "indexed_relationship";
  else if (family == "UNSUPPORTED") target_judgment.relation_name = "self_adjoint";
  if (family == "NEGATIVE") {
    if (negative_kind == "false-required-property") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "self_adjoint";
    } else if (negative_kind == "missing-space-relation") {
      target_judgment.kind = JudgmentKind::Inclusion;
      target_judgment.relation_name = "restriction_to";
    } else if (negative_kind == "wrong-tensor-structure") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "tensor_product";
    } else if (negative_kind == "wrong-index-offset") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "indexed_relationship";
      target_judgment.side_conditions.push_back(
          Constraint{ConstraintKind::Index, ConstraintRelation::Equals, "offset", "k+2"});
    } else if (negative_kind == "missing-context-assumption") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "adjoint_of";
    } else if (negative_kind == "regime-conflict") {
      target_judgment.kind = JudgmentKind::Definedness;
      target_judgment.relation_name = "definedness";
      target_judgment.regime.constraints.push_back(
          Constraint{ConstraintKind::Geometry, ConstraintRelation::Equals, "geometry", "different-regime"});
      target_judgment.regime.refresh_id();
    } else if (negative_kind == "partial-semantic-fact") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "preserves_property";
    } else if (negative_kind == "analogy-temptation") {
      target_judgment.kind = JudgmentKind::Analogy;
      target_judgment.relation_name = "analogy";
    } else if (negative_kind == "inverse-signature-without-law") {
      target_judgment.kind = JudgmentKind::InverseLaw;
      target_judgment.relation_name = "two_sided_inverse";
    } else if (negative_kind == "unsupported-semantic-language") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "tensor_dual_restriction";
    }
  }
  target_judgment.refresh_id();

  Problem problem;
  problem.theory = std::move(theory);
  problem.context = std::move(context);
  problem.target = std::move(target_judgment);
  problem.scope.quotient_scope.theory_id = problem.theory.id;
  problem.scope.quotient_scope.theory_version = problem.theory.version;
  problem.scope.quotient_scope.grammar_id = "fresh-evaluation-grammar-v1";
  problem.scope.quotient_scope.allowed_construction_kinds = {"atlas.primitive", "composition", "constructor"};
  problem.scope.quotient_scope.max_depth = depth;
  problem.scope.quotient_scope.candidate_budget = budget;
  problem.scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  problem.scope.quotient_scope.context_id = problem.context.id;
  problem.scope.quotient_scope.regime = problem.context.active_regime;
  problem.scope.quotient_scope.deterministic_seed = 2601;
  problem.scope.forward_grammar_id = "fresh-evaluation-grammar-v1";
  problem.scope.backward_rule_set_id = "frozen-current-rules-v1";
  problem.scope.max_forward_depth = depth;
  problem.scope.max_backward_depth = depth + 2;
  problem.scope.candidate_budget = budget;
  problem.scope.deterministic_seed = 2601;
  problem.scope.refresh_id();
  problem.refresh_id();
  (void)positive;
  return problem;
}

std::string expected_for(std::size_t number, const std::string& family, bool opaque) {
  const auto p = Expression::operator_reference(op_id(number, "p", opaque));
  const auto qid = Expression::operator_reference(op_id(number, "q", opaque));
  if (family == "COMPOSITION" || family == "ALTERNATIVE" || family == "RICH") return Expression::composition(qid, p)->canonical();
  if (family == "ADJOINT") return Expression::adjoint(p)->canonical();
  if (family == "INVERSE") return Expression::inverse_candidate(p, "TWO_SIDED_INVERSE_CANDIDATE")->canonical();
  if (family == "COMMUTATOR") return Expression::commutator(p, qid)->canonical();
  if (family == "CONJUGATION") return Expression::conjugation(Expression::operator_reference(op_id(number, "g", opaque)),
                                                                Expression::operator_reference(op_id(number, "x", opaque)))->canonical();
  if (family == "INDEXED") return Expression::indexed_operator_reference(op_id(number, "f", opaque), {IndexTerm::variable("k")})->canonical();
  if (family == "DEPTH3") {
    const auto r = Expression::operator_reference(op_id(number, "r", opaque));
    const auto s = Expression::operator_reference(op_id(number, "s", opaque));
    return Expression::composition(s, Expression::composition(r, Expression::composition(qid, p)))->canonical();
  }
  return {};
}

Spec make_spec(std::size_t number, const std::string& tier, const std::string& family, const std::string& category,
               bool positive, bool rich_path = false, std::size_t depth = 1, std::size_t budget = 0, bool opaque = false) {
  Spec spec;
  spec.id = "layer26b.fresh." + tier + "." + std::to_string(number);
  spec.tier = tier;
  spec.category = family == "NEGATIVE" ? category + ":" + negative_variant(number) : category;
  spec.family = family;
  spec.hidden_target = positive ? "heldout.answer." + std::to_string(number) : "heldout.negative.answer." + std::to_string(number);
  spec.expected_expression = positive ? expected_for(number, family, opaque) : std::string{};
  spec.relation = family == "NEGATIVE" ? negative_variant(number) : family == "ADJOINT" ? "adjoint_of" : family == "INVERSE" ? "two_sided_inverse" :
                  family == "COMMUTATOR" ? "commutator_form" : family == "CONJUGATION" ? "conjugation_of" :
                  family == "INDEXED" ? "indexed_relationship" : family == "UNSUPPORTED" ? "self_adjoint" : "definedness";
  spec.depth = depth;
  spec.budget = budget;
  spec.positive = positive;
  spec.opaque = opaque;
  spec.path = rich_path ? "L22" : "L21";
  spec.target_visibility = tier == "A" ? "target-public/path-hidden" : "target-type-only";
  spec.nearest_historical_family = family == "NEGATIVE" ? "Layer20-negative-controls" : "Layer21-" + family;
  spec.removed = {"hidden target operator record", "target-specific aliases", "target-specific description",
                  "target-specific relation IDs", "target-specific source references", "expected answer metadata"};
  spec.prerequisites = {"typed operator signatures", "context and active regime", "current constructor grammar"};
  if (family == "ADJOINT") spec.prerequisites.push_back("inner-product assumptions on both spaces");
  if (family == "INVERSE") spec.prerequisites.push_back("invertibility fact (if supplied; otherwise UNKNOWN)");
  if (family == "COMMUTATOR") spec.prerequisites.push_back("additive-linear endomorphism structure");
  if (family == "CONJUGATION") spec.prerequisites.push_back("transform invertibility");
  if (family == "INDEXED") spec.prerequisites.push_back("declared family index parameter k");
  if (family == "NEGATIVE") spec.prerequisites.push_back("negative-control condition: " + negative_variant(number));
  spec.fingerprint = {"fresh primitive signature " + family, "target property " + spec.relation,
                      "constructor family " + family, "expression depth " + std::to_string(depth),
                      std::string("index pattern ") + (family == "INDEXED" ? "variable:k" : "none"),
                      "space relation fresh-space-" + std::to_string(number),
                      family == "NEGATIVE" ? "negative pattern " + negative_variant(number) : ""};
  spec.problem = make_problem(number, family, depth, budget, opaque, positive, rich_path, false);
  return spec;
}

std::vector<Spec> build_suite() {
  std::vector<Spec> result;
  std::size_t n = 0;
  for (std::size_t i = 0; i < 12; ++i) result.push_back(make_spec(n++, "A", i % 5 == 0 ? "ADJOINT" : i % 5 == 1 ? "INVERSE" : i % 5 == 2 ? "COMMUTATOR" : i % 5 == 3 ? "CONJUGATION" : "COMPOSITION", "known-structure", true));
  for (std::size_t i = 0; i < 10; ++i) result.push_back(make_spec(n++, "B", i % 2 ? "ALTERNATIVE" : "COMPOSITION", "path-hidden-recovery", true));
  for (std::size_t i = 0; i < 10; ++i) result.push_back(make_spec(n++, "C", i % 3 == 0 ? "ADJOINT" : i % 3 == 1 ? "INVERSE" : "COMPOSITION", "target-removed", true));
  for (std::size_t i = 0; i < 8; ++i) result.push_back(make_spec(n++, "D", "UNSUPPORTED", "not-a-standalone-primitive", true));
  for (std::size_t i = 0; i < 8; ++i) result.push_back(make_spec(n++, "E", "DEPTH3", "depth-three-composition", true, false, 3));
  const std::vector<std::pair<std::string, std::string>> rich_families = {
      {"ADJOINT", "rich-adjoint-prerequisites"}, {"INVERSE", "rich-invertibility"},
      {"COMMUTATOR", "rich-linearity-preservation"}, {"CONJUGATION", "rich-preservation"},
      {"INDEXED", "rich-indexed-graded"}, {"UNSUPPORTED", "rich-tensor-structure"},
      {"UNSUPPORTED", "rich-dual-relation"}, {"UNSUPPORTED", "rich-inclusion-restriction"}};
  for (const auto& [family, category] : rich_families)
    result.push_back(make_spec(n++, "F", family, category, true, true));
  for (std::size_t i = 0; i < 10; ++i) result.push_back(make_spec(n++, "G", "NEGATIVE", "negative-control", false));
  for (std::size_t i = 0; i < 3; ++i) result.push_back(make_spec(n++, "H", "ALTERNATIVE", "multiple-valid-forms", true));
  result.push_back(make_spec(n++, "I", "COMPOSITION", "budget-control", true, false, 2, 1));
  result.push_back(make_spec(n++, "I", "INVERSE", "unknown-control", true));
  result.push_back(make_spec(n++, "I", "UNSUPPORTED", "unsupported-control", true, true));
  result.push_back(make_spec(n++, "I", "COMMUTATOR", "budget-control-2", true, false, 2, 1));
  return result;
}

struct CaseRun {
  Spec spec;
  std::vector<std::string> outputs;
  std::vector<std::string> candidate_ids;
  std::vector<std::string> proof_plan_ids;
  std::vector<std::string> proof_statuses;
  std::vector<std::string> verification_statuses;
  std::string engine_status;
  std::string termination;
  std::size_t raw{0};
  std::size_t retained{0};
  std::size_t unknown{0};
  std::size_t invalid{0};
  std::size_t merges{0};
  double runtime_ms{0.0};
  std::string classification;
  std::string scorer_outcome;
  bool target_blind{true};
  bool leakage_free{true};
  bool expected_visible{false};
  bool benchmark_id_visible{false};
  bool target_specific_branch{false};
  bool false_positive{false};
};
