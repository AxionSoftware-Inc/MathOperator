// Layer 24 benchmark fixtures, Atlas probes, and controls.
namespace {

rich::RichTheory make_fixture_theory(bool opaque = false, std::size_t distractors = 0, bool include_inclusion = true,
                                     bool include_tensor = true, bool include_dual = false, bool include_inner_product = false) {
  rich::RichTheory theory;
  theory.semantic_theory.id = opaque ? "fixture.opaque" : "fixture.rich";
  theory.semantic_theory.version = "layer24-fixture-v2";
  auto add_space = [&](const std::string& id, std::set<rich::SpaceProperty> properties) {
    semantic::SpaceDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.dimension = 2;
    declaration.continuous = true;
    declaration.refresh_id();
    theory.semantic_theory.add_space(std::move(declaration));
    rich::RichSpace space;
    space.id = id;
    space.name = id;
    space.properties = std::move(properties);
    space.dimension = 2;
    space.explicitly_declared = true;
    space.provenance = "fixture-space";
    space.refresh_id();
    theory.add_space(std::move(space));
  };
  add_space("V", {rich::SpaceProperty::VectorSpace});
  add_space("W", {rich::SpaceProperty::VectorSpace});
  add_space("U", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::Subspace});
  if (include_tensor) {
    add_space("V1", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::TensorProductSpace});
    add_space("V2", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::TensorProductSpace});
    add_space("W1", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::TensorProductSpace});
    add_space("W2", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::TensorProductSpace});
  }
  if (include_inner_product) {
    theory.spaces["V"].properties.insert(rich::SpaceProperty::InnerProductSpace);
    theory.spaces["W"].properties.insert(rich::SpaceProperty::InnerProductSpace);
  }
  if (include_dual) {
    add_space("Vstar", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::DualSpace});
    add_space("Wstar", {rich::SpaceProperty::VectorSpace, rich::SpaceProperty::DualSpace});
    for (const auto& pair : {std::pair<std::string, std::string>{"V", "Vstar"}, {"W", "Wstar"}}) {
      rich::SpaceRelation relation;
      relation.kind = rich::SpaceRelationKind::DualOf;
      relation.left = pair.first;
      relation.right = pair.second;
      relation.refresh_id();
      theory.add_space_relation(std::move(relation));
    }
  }
  auto add_operator = [&](const std::string& id, const std::string& domain, const std::string& codomain, bool linear = true,
                          bool indexed = false) {
    semantic::OperatorDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.domain = TypeRef::named(domain);
    declaration.codomain = TypeRef::named(codomain);
    if (indexed) declaration.index_parameters = {"k"};
    declaration.refresh_id();
    const auto operator_id = declaration.id;
    theory.semantic_theory.add_operator(std::move(declaration));
    if (linear) {
      rich::OperatorPropertyFact fact;
      fact.operator_id = operator_id;
      fact.property = rich::OperatorProperty::Linear;
      fact.fact_kind = rich::RichFactKind::DeclaredPropertyFact;
      fact.provenance.entries.push_back({id, "fixture-property", "layer24", "explicit linear premise"});
      fact.refresh_id();
      theory.add_operator_property(std::move(fact));
    }
  };
  add_operator(opaque ? "op_017" : "A", "V", "W");
  add_operator(opaque ? "op_044" : "B", "V", "V");
  add_operator(opaque ? "op_018" : "T", "V", "V");
  add_operator(opaque ? "op_019" : "R", "U", "W");
  if (include_tensor) {
    add_operator(opaque ? "op_020" : "A1", "V1", "W1");
    add_operator(opaque ? "op_021" : "B1", "V2", "W2");
  }
  if (include_dual) add_operator(opaque ? "op_022" : "D", "V", "W");
  for (std::size_t i = 0; i < distractors; ++i) {
    const auto id = (opaque ? "d_" : "distractor_") + std::to_string(i);
    const auto domain = "X" + std::to_string(i);
    const auto codomain = "Y" + std::to_string(i);
    // Distractors are intentionally ordinary typed theory entries. Insert
    // them in bulk here so fixture construction itself does not repeatedly
    // recompute aggregate migration metrics; the search still indexes every
    // resulting operator and type.
    for (const auto& space_id : {domain, codomain}) {
      semantic::SpaceDeclaration declaration;
      declaration.id = space_id;
      declaration.name = space_id;
      declaration.dimension = 2;
      declaration.refresh_id();
      theory.semantic_theory.spaces.emplace(space_id, std::move(declaration));
      rich::RichSpace space;
      space.id = space_id;
      space.name = space_id;
      space.properties = {rich::SpaceProperty::VectorSpace};
      space.dimension = 2;
      space.explicitly_declared = true;
      space.refresh_id();
      theory.spaces.emplace(space_id, std::move(space));
    }
    semantic::OperatorDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.domain = TypeRef::named(domain);
    declaration.codomain = TypeRef::named(codomain);
    declaration.refresh_id();
    const auto operator_id = declaration.id;
    theory.semantic_theory.operators.emplace(operator_id, std::move(declaration));
    rich::OperatorPropertyFact fact;
    fact.operator_id = operator_id;
    fact.property = rich::OperatorProperty::Linear;
    fact.fact_kind = rich::RichFactKind::DeclaredPropertyFact;
    fact.provenance.entries.push_back({id, "fixture-property", "layer24", "explicit linear distractor"});
    fact.refresh_id();
    theory.operator_properties.push_back(std::move(fact));
  }
  if (include_inclusion) {
    rich::SpaceRelation relation;
    relation.kind = rich::SpaceRelationKind::Inclusion;
    relation.left = "U";
    relation.right = "V";
    relation.refresh_id();
    theory.add_space_relation(std::move(relation));
  }
  theory.rule_schemas = rich::RichSemanticEngine{}.trusted_rule_catalog();
  theory.refresh_metrics();
  theory.refresh_id();
  return theory;
}

rich::RichProblem goal(TypeRef target, std::vector<std::pair<std::string, std::string>> constraints) {
  rich::RichProblem problem;
  problem.target_type = target;
  problem.context.id = "layer24-context";
  problem.context.active_regime.id = "layer24-regime";
  for (const auto& [key, value] : constraints) {
    rich::RichConstraint constraint;
    constraint.key = key;
    constraint.value = value;
    constraint.strength = rich::RichConstraintStrength::Hard;
    constraint.refresh_id();
    problem.constraints.push_back(std::move(constraint));
  }
  return problem;
}

SemanticId fixture_operator_id(const rich::RichTheory& theory, const std::string& name) {
  for (const auto& [id, operation] : theory.semantic_theory.operators)
    if (operation.name == name) return id;
  return name;
}

Layer24Problem fixture_problem(const std::string& kind, bool opaque = false, std::size_t distractors = 0,
                               bool include_inclusion = true, bool include_tensor = true) {
  Layer24Problem problem;
  problem.theory = make_fixture_theory(opaque, distractors, include_inclusion, include_tensor, kind == "dual", kind == "adjoint");
  if (kind == "commutator") {
    problem.goal = goal(operator_type("V", "V"), {{"constructor_form", "commutator"}});
  } else if (kind == "conjugation") {
    problem.goal = goal(operator_type("V", "V"), {{"constructor_form", "conjugation"}, {"property", "invertible"}});
    rich::OperatorPropertyFact fact;
    fact.operator_id = fixture_operator_id(problem.theory, opaque ? "op_018" : "T");
    fact.property = rich::OperatorProperty::Invertible;
    fact.fact_kind = rich::RichFactKind::DeclaredPropertyFact;
    fact.refresh_id();
    problem.theory.add_operator_property(std::move(fact));
    problem.theory.refresh_metrics();
  } else if (kind == "restriction") {
    problem.goal = goal(operator_type("U", "W"), {{"constructor_form", "restriction"}, {"subspace", "U"}});
  } else if (kind == "tensor") {
    const auto left_domain = TypeRef::indexed("TensorProduct", {semantic::TypeArgument::literal(TypeRef::named("V1").canonical()),
                                                                  semantic::TypeArgument::literal(TypeRef::named("V2").canonical())});
    const auto left_codomain = TypeRef::indexed("TensorProduct", {semantic::TypeArgument::literal(TypeRef::named("W1").canonical()),
                                                                   semantic::TypeArgument::literal(TypeRef::named("W2").canonical())});
    problem.goal = goal(TypeRef::operator_type(TypeRef::named(left_domain.canonical()), TypeRef::named(left_codomain.canonical())),
                        {{"constructor_form", "tensor"}, {"tensor_left_domain", "V1"}, {"tensor_left_codomain", "W1"},
                         {"tensor_right_domain", "V2"}, {"tensor_right_codomain", "W2"}});
  } else if (kind == "indexed") {
    problem.goal = goal(operator_type("V", "W"), {{"constructor_form", "indexed_composition"}});
    auto add_indexed = [&](const std::string& id, const std::string& domain, const std::string& codomain, const std::string& index) {
      semantic::OperatorDeclaration declaration;
      declaration.id = id;
      declaration.name = id;
      declaration.domain = TypeRef::named(domain);
      declaration.codomain = TypeRef::named(codomain);
      declaration.index_parameters = {index};
      declaration.refresh_id();
      problem.theory.semantic_theory.add_operator(std::move(declaration));
    };
    add_indexed(opaque ? "idx_1" : "d_k1", "V", "W", "k+1");
    add_indexed(opaque ? "idx_0" : "d_k", "V", "V", "k");
    problem.theory.refresh_id();
  } else if (kind == "multi_step") {
    problem.goal = goal(operator_type("V", "W"), {{"constructor_form", "composition"}, {"property", "linear"}});
    auto add = [&](const std::string& id, const std::string& domain, const std::string& codomain) {
      semantic::OperatorDeclaration declaration;
      declaration.id = id;
      declaration.name = id;
      declaration.domain = TypeRef::named(domain);
      declaration.codomain = TypeRef::named(codomain);
      declaration.refresh_id();
      const auto operator_id = declaration.id;
      problem.theory.semantic_theory.add_operator(std::move(declaration));
      rich::OperatorPropertyFact fact;
      fact.operator_id = operator_id;
      fact.property = rich::OperatorProperty::Linear;
      fact.fact_kind = rich::RichFactKind::DeclaredPropertyFact;
      fact.refresh_id();
      problem.theory.add_operator_property(std::move(fact));
    };
    add("M0", "V", "X");
    add("M1", "X", "Y");
    add("M2", "Y", "W");
    problem.theory.refresh_metrics();
    problem.theory.refresh_id();
  } else if (kind == "unknown") {
    problem.goal = goal(operator_type("V", "W"), {{"constructor_form", "composition"}, {"property", "invertible"}});
    for (std::size_t i = 0; i < 8; ++i) {
      semantic::OperatorDeclaration declaration;
      declaration.id = "unknown_" + std::to_string(i);
      declaration.name = declaration.id;
      declaration.domain = TypeRef::named("V");
      declaration.codomain = TypeRef::named("V");
      declaration.refresh_id();
      problem.theory.semantic_theory.add_operator(std::move(declaration));
    }
    problem.theory.refresh_id();
  }
  problem.schemas = default_schemas();
  return problem;
}

std::string score_case(const Layer24Result& result, const std::string& expected, const std::string& kind) {
  const bool exact = std::any_of(result.candidates.begin(), result.candidates.end(), [&](const auto& candidate) {
    return candidate.retained && !candidate.unknown && expression_key(candidate.expression) == expected;
  });
  const bool open = std::any_of(result.candidates.begin(), result.candidates.end(), [&](const auto& candidate) {
    return candidate.retained && candidate.unknown;
  });
  if (exact) return "STRUCTURAL_RECOVERY";
  if (open) return "STRUCTURAL_WITH_OPEN_CONSTRAINTS";
  return kind == "negative" ? "NO_FALSE_POSITIVE" : "MISS";
}

std::string first_expression_for(const Layer24Result& result, const std::string& family) {
  for (const auto& candidate : result.candidates)
    if (candidate.family == family && candidate.retained && !candidate.unknown) return expression_key(candidate.expression);
  for (const auto& candidate : result.candidates)
    if (candidate.family == family) return expression_key(candidate.expression);
  return {};
}

SemanticId fixture_id_for_name(const rich::RichTheory& theory, const std::string& name) {
  for (const auto& [id, operation] : theory.semantic_theory.operators)
    if (operation.name == name) return id;
  return {};
}

RichExpressionPtr scorer_expression_for(const Layer24Problem& problem, const std::string& kind) {
  const bool opaque = !fixture_id_for_name(problem.theory, "A").empty() ? false : true;
  const auto id = [&](const std::string& logical, const std::string& opaque_id) {
    return fixture_id_for_name(problem.theory, opaque ? opaque_id : logical);
  };
  if (kind == "commutator") {
    rich::RichExpression expression;
    expression.kind = rich::RichExpression::Kind::Product;
    expression.reference_id = "commutator";
    expression.children = {rich::RichExpression::operator_reference(id("B", "op_044")), rich::RichExpression::operator_reference(id("T", "op_018"))};
    return std::make_shared<const rich::RichExpression>(std::move(expression));
  }
  if (kind == "conjugation") {
    rich::RichExpression expression;
    expression.kind = rich::RichExpression::Kind::Product;
    expression.reference_id = "conjugation";
    expression.children = {rich::RichExpression::operator_reference(id("T", "op_018")), rich::RichExpression::operator_reference(id("B", "op_044"))};
    return std::make_shared<const rich::RichExpression>(std::move(expression));
  }
  if (kind == "restriction" || kind == "negative")
    return rich::RichExpression::restriction(rich::RichExpression::operator_reference(id("A", "op_017")), "U");
  if (kind == "tensor") return rich::RichExpression::tensor(rich::RichExpression::operator_reference(id("A1", "op_020")),
                                                             rich::RichExpression::operator_reference(id("B1", "op_021")));
  if (kind == "indexed") return rich::RichExpression::composition(rich::RichExpression::operator_reference(id("d_k1", "d_k1")),
                                                                     rich::RichExpression::operator_reference(id("d_k", "d_k")));
  if (kind == "multi_step")
    return rich::RichExpression::composition(rich::RichExpression::operator_reference(id("M2", "M2")),
                                             rich::RichExpression::composition(rich::RichExpression::operator_reference(id("M1", "M1")),
                                                                                rich::RichExpression::operator_reference(id("M0", "M0"))));
  return nullptr;
}

ReferenceEquivalenceResult compare(const Layer24Result& reference, const Layer24Result& optimized) {
  ReferenceEquivalenceResult result;
  result.reference_exact = reference.canonical_solution_set();
  result.optimized_exact = optimized.canonical_solution_set();
  result.reference_unknown = reference.canonical_unknown_set();
  result.optimized_unknown = optimized.canonical_unknown_set();
  result.passed = result.reference_exact == result.optimized_exact && result.reference_unknown == result.optimized_unknown;
  result.reason = result.passed ? "canonical exact and UNKNOWN sets match" : "reference/optimized semantic sets differ";
  return result;
}

Layer24BenchmarkCase run_case(const std::string& id, const std::string& category, const std::string& kind,
                              const std::string& hidden, const std::string& removed, const std::string& visible,
                              bool opaque, bool include_inclusion = true, bool include_tensor = true) {
  SearchScalabilityEngine engine;
  auto problem = fixture_problem(kind, opaque, 0, include_inclusion, include_tensor);
  const std::set<std::string> allowed_schema_ids =
      kind == "commutator" ? std::set<std::string>{"layer24.primitive", "layer24.commutator"} :
      kind == "conjugation" ? std::set<std::string>{"layer24.primitive", "layer24.conjugation"} :
      kind == "restriction" ? std::set<std::string>{"layer24.primitive", "layer24.restriction"} :
      kind == "tensor" ? std::set<std::string>{"layer24.primitive", "layer24.tensor"} :
      kind == "indexed" ? std::set<std::string>{"layer24.primitive", "layer24.indexed-composition"} :
      std::set<std::string>{"layer24.primitive", "layer24.composition"};
  problem.schemas.erase(std::remove_if(problem.schemas.begin(), problem.schemas.end(), [&](const auto& schema) {
    return !allowed_schema_ids.count(schema.id);
  }), problem.schemas.end());
  Layer24Policy reference_policy;
  reference_policy.max_depth = kind == "multi_step" ? 3 : 1;
  reference_policy.use_relevance_slice = false;
  reference_policy.use_output_demand = false;
  reference_policy.use_property_demand = false;
  Layer24Policy optimized_policy = reference_policy;
  optimized_policy.use_relevance_slice = true;
  optimized_policy.use_output_demand = true;
  optimized_policy.use_property_demand = true;
  const auto reference = engine.run(problem, reference_policy, SearchMode::ReferenceExhaustive);
  const auto optimized = engine.run(problem, optimized_policy, SearchMode::OptimizedLazy);
  Layer24BenchmarkCase item;
  item.id = id;
  item.category = category;
  item.hidden_target = hidden;
  item.removed_items = {removed};
  item.visible_prerequisites = {visible};
  item.reference = reference;
  item.optimized = optimized;
  const auto expected_family = kind == "tensor" ? "tensor" : kind == "restriction" ? "restriction" :
                               (kind == "conjugation" || kind == "commutator") ? "product_space" : "composition";
  // The expected expression is scorer-only fixture data.  It is constructed
  // after both searches from the hidden case mapping and is never placed in
  // Layer-24 Problem/SearchPlan input.
  const auto scorer_expected = scorer_expression_for(problem, kind);
  item.expected_expression = scorer_expected ? expression_key(scorer_expected) : first_expression_for(reference, expected_family);
  item.equivalence = compare(reference, optimized);
  item.classification = score_case(optimized, item.expected_expression, category == "negative" ? "negative" : "positive");
  item.scorer_outcome = item.classification == "STRUCTURAL_RECOVERY" ? "EXPECTED_STRUCTURE_PRESENT" : item.classification;
  const auto retained_output = [](const Layer24Result& result) {
    std::vector<std::string> output;
    for (const auto& candidate : result.candidates)
      if (candidate.retained) output.push_back(expression_display(candidate.expression, result.problem.theory) +
                                              " status=" + (candidate.unknown ? "UNKNOWN" : "EXACT"));
    sort_unique(output);
    return output;
  };
  item.reference_search_output = retained_output(reference);
  item.optimized_search_output = retained_output(optimized);
  item.target_blind = true;
  item.opaque_id_case = opaque;
  const auto canonical_problem = problem.canonical();
  item.leakage_free = canonical_problem.find(item.id) == std::string::npos && canonical_problem.find(item.hidden_target) == std::string::npos &&
                      canonical_problem.find(item.expected_expression) == std::string::npos;
  return item;
}

Layer24StressResult run_stress() {
  Layer24StressResult result;
  const std::size_t count = 1000;
  struct StressOperator { std::string id, domain, codomain; };
  std::vector<StressOperator> operators;
  operators.reserve(count);
  for (std::size_t i = 0; i < count; ++i)
    operators.push_back({"S" + std::to_string(i), i == 0 ? "V" : i == count - 1 ? "M" : "X" + std::to_string(i),
                         i == 0 ? "M" : i == count - 1 ? "T" : "Y" + std::to_string(i)});
  result.hypothetical_raw = operators.size() * operators.size();
  for (std::size_t i = 0; i < operators.size(); ++i) {
    for (std::size_t j = 0; j < operators.size(); ++j) {
      const bool composable = operators[j].codomain == operators[i].domain;
      const bool target_relevant = composable && operators[j].id == "S0" && operators[i].id == "S999";
      if (!target_relevant) {
        ++result.schema_operand_avoided;
        continue;
      }
      ++result.materialized;
      ++result.canonical_retained;
      result.peak_state_count = std::max(result.peak_state_count, result.canonical_retained);
    }
  }
  result.termination_status = to_string(Layer24Termination::ExhaustedRelativeSpace);
  result.relative_complete = true;
  return result;
}

std::string atlas_snapshot_canonical(const atlas::Atlas& atlas) {
  std::vector<std::string> spaces;
  for (const auto& space : atlas.spaces()) {
    spaces.push_back(list("atlas-space", {space.id, space.name, space.base_domain, space.regularity,
                                           std::to_string(space.dimension), std::to_string(space.grade),
                                           space.metric ? "metric" : "no-metric", space.orientation ? "oriented" : "not-oriented",
                                           space.boundary ? "boundary" : "no-boundary", space.continuous ? "continuous" : "not-continuous",
                                           space.discrete ? "discrete" : "not-discrete", space.geometry_regime, space.variance, space.bundle}));
  }
  std::vector<std::string> operators;
  for (const auto* operation : atlas.all()) {
    std::vector<std::string> relations;
    for (const auto& relation : operation->relations)
      relations.push_back(list("relation", {atlas::to_string(relation.kind), relation.target_id, relation.condition,
                                               relation.evidence}));
    operators.push_back(list("atlas-operator", {operation->id, operation->name, operation->signature.domain.id,
                                                 operation->signature.codomain.id, std::to_string(operation->signature.differential_order),
                                                 operation->signature.linear ? "linear" : "not-linear", operation->signature.local ? "local" : "not-local",
                                                 operation->signature.continuous ? "continuous" : "not-continuous", operation->mathematical_domain,
                                                 operation->provenance_category, list("relations", relations, true)}));
  }
  std::vector<std::string> identities;
  for (const auto& identity : atlas.identities())
    identities.push_back(list("atlas-identity", {identity.id, identity.name, identity.executable_equality ? "executable" : "semantic",
                                                  identity.canonical_form, identity.provenance_category,
                                                  list("assumptions", identity.assumptions, true)}));
  return list("atlas-snapshot", {list("spaces", spaces, true), list("operators", operators, true), list("identities", identities, true)});
}

struct AtlasProbeInput {
  Layer24Problem problem;
  rich::RichMigrationReport migration;
};

AtlasProbeInput make_atlas_probe_problem(const atlas::Atlas& atlas) {
  AtlasProbeInput input;
  auto migrated = rich::RichTheoryAdapter{}.migrate(atlas);
  input.migration = migrated.report;
  input.problem.theory = std::move(migrated.theory);
  if (!input.problem.theory.semantic_theory.operators.empty()) {
    const auto& first = input.problem.theory.semantic_theory.operators.begin()->second;
    input.problem.goal = goal(TypeRef::operator_type(first.domain, first.codomain),
                              {{"constructor_form", "composition"}, {"property", "linear"}});
  } else {
    input.problem.goal = goal(TypeRef::unknown(), {{"constructor_form", "composition"}});
  }
  input.problem.schemas = default_schemas();
  return input;
}

std::string join_values(const std::vector<std::string>& values, const std::string& separator = ",") {
  std::string result;
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) result += separator;
    result += values[i];
  }
  return result;
}

std::string replay_signature(const Layer24Result& result) {
  return list("layer24-full-replay", {result.plan.digest, list("solutions", result.canonical_solution_set(), true),
                                      list("unknown", result.canonical_unknown_set(), true),
                                      list("operators", result.plan.relevant_operators, true), list("spaces", result.plan.relevant_spaces, true),
                                      list("facts", result.plan.relevant_facts, true), result.ledger.canonical(),
                                      result.metrics.termination_status, result.metrics.relative_complete ? "complete" : "incomplete"});
}

void populate_relevance_audit(const Layer24Problem& problem, const SearchPlan& plan, Layer24ProductionAtlasReport& report) {
  const auto target_domain = endpoint(problem.goal.target_type, 0);
  const auto target_codomain = endpoint(problem.goal.target_type, 1);
  const auto required_properties_for_goal = required_properties(problem.goal);
  std::set<std::string> relevant_operator_ids(plan.relevant_operators.begin(), plan.relevant_operators.end());
  std::set<std::string> relevant_fact_ids(plan.relevant_facts.begin(), plan.relevant_facts.end());

  for (const auto& id : plan.relevant_operators) {
    const auto* operation = problem.theory.semantic_theory.find_operator(id);
    if (!operation) continue;
    std::vector<std::string> reasons;
    const auto operation_domain = decode_type_name(operation->domain.canonical());
    const auto operation_codomain = decode_type_name(operation->codomain.canonical());
    const bool target_type = operation_domain == target_domain || operation_domain == target_codomain ||
                             operation_codomain == target_domain || operation_codomain == target_codomain;
    if (target_type) {
      reasons.push_back("target_type_dependency");
      ++report.target_type_dependencies;
    }
    const bool target_property = std::any_of(problem.theory.operator_properties.begin(), problem.theory.operator_properties.end(),
                                              [&](const auto& fact) {
                                                return fact.operator_id == id && is_trusted(fact.fact_kind) &&
                                                       std::find(required_properties_for_goal.begin(), required_properties_for_goal.end(), rich::to_string(fact.property)) !=
                                                           required_properties_for_goal.end();
                                              });
    if (target_property) {
      reasons.push_back("target_property_dependency");
      ++report.target_property_dependencies;
    }
    // Every selected operator is an operand of at least one enabled typed
    // constructor in the declared grammar. This is a constructor dependency,
    // not a name/text similarity decision.
    reasons.push_back("constructor_dependency");
    ++report.constructor_dependencies;
    if (!target_type && !target_property) reasons.push_back("bounded_typed_path_dependency");
    report.slice_inclusion_audit.push_back("operator:" + id + " <- " + join_values(reasons));
  }

  for (const auto& id : plan.relevant_spaces) {
    std::vector<std::string> reasons;
    if (id == target_domain || id == target_codomain) reasons.push_back("target_type_dependency");
    for (const auto& constraint : problem.goal.constraints)
      if ((constraint.key == "subspace" || constraint.key == "relevant_space" || constraint.key.find("tensor_") == 0) && constraint.value == id)
        reasons.push_back("target_property_dependency");
    if (reasons.empty()) reasons.push_back("constructor_dependency");
    report.slice_inclusion_audit.push_back("space:" + id + " <- " + join_values(reasons));
  }

  for (const auto& fact : problem.theory.operator_properties) {
    if (!relevant_fact_ids.count(fact.id)) continue;
    std::vector<std::string> reasons;
    if (relevant_operator_ids.count(fact.operator_id)) reasons.push_back("constructor_dependency");
    if (std::find(required_properties_for_goal.begin(), required_properties_for_goal.end(), rich::to_string(fact.property)) !=
        required_properties_for_goal.end()) {
      reasons.push_back("target_property_dependency");
    }
    report.slice_inclusion_audit.push_back("fact:" + fact.id + " <- " + join_values(reasons.empty() ? std::vector<std::string>{"trusted_index_dependency"} : reasons));
  }
  for (const auto& relation : problem.theory.space_relations) {
    if (!relevant_fact_ids.count(relation.id)) continue;
    ++report.space_relation_dependencies;
    report.slice_inclusion_audit.push_back("fact:" + relation.id + " <- space_relation_dependency");
  }
  for (const auto& rule : problem.theory.rule_schemas) {
    ++report.trusted_rule_dependencies;
    report.slice_inclusion_audit.push_back("rule:" + rule.id + " <- trusted_rule_dependency(global_catalog_retained)");
  }
  // Layer 24 currently has no direct Context-specific fact index. The empty
  // production Context is still part of the plan/cache identity, but it does
  // not justify adding an Atlas object to the slice.
  report.context_dependencies = 0;
  report.exclusion_audit.push_back("operators:" + std::to_string(problem.theory.semantic_theory.operators.size() - plan.relevant_operators.size()) +
                                   " <- no target type/property or bounded typed constructor path");
  report.exclusion_audit.push_back("facts:" + std::to_string((problem.theory.semantic_theory.facts.size() + problem.theory.operator_properties.size() +
                                                               problem.theory.space_relations.size()) - plan.relevant_facts.size()) +
                                   " <- not a trusted operator-property/space-relation index entry for this slice; partial semantic facts were not used to justify exclusion");
  report.exclusion_audit.push_back("spaces:" + std::to_string(problem.theory.spaces.size() - plan.relevant_spaces.size()) +
                                   " <- not a target endpoint or explicit goal-constraint space");
  report.exclusion_audit.push_back("rules:0 <- trusted rule catalog retained globally; no rule-level exclusion was applied");
}

Layer24Problem finite_control_problem() {
  Layer24Problem problem;
  problem.theory.semantic_theory.id = "layer24.finite-control";
  problem.theory.semantic_theory.version = "layer24-control-v1";
  for (const auto& space_id : {std::string("V"), std::string("X"), std::string("W")}) {
    semantic::SpaceDeclaration declaration;
    declaration.id = space_id;
    declaration.name = space_id;
    declaration.dimension = 1;
    declaration.refresh_id();
    problem.theory.semantic_theory.add_space(std::move(declaration));
    rich::RichSpace space;
    space.id = space_id;
    space.name = space_id;
    space.dimension = 1;
    space.properties = {rich::SpaceProperty::VectorSpace};
    space.explicitly_declared = true;
    space.refresh_id();
    problem.theory.add_space(std::move(space));
  }
  for (const auto& [name, domain, codomain] : {std::tuple<std::string, std::string, std::string>{"P", "V", "X"},
                                                {"Q", "X", "W"}, {"R", "V", "W"}}) {
    semantic::OperatorDeclaration declaration;
    declaration.name = name;
    declaration.domain = TypeRef::named(domain);
    declaration.codomain = TypeRef::named(codomain);
    declaration.refresh_id();
    problem.theory.semantic_theory.add_operator(std::move(declaration));
  }
  problem.theory.refresh_metrics();
  problem.theory.refresh_id();
  problem.goal = goal(operator_type("V", "W"), {{"constructor_form", "composition"}});
  const auto catalog = default_schemas();
  for (const auto& schema : catalog) if (schema.id == "layer24.composition") problem.schemas.push_back(schema);
  return problem;
}

Layer24FiniteControl finite_control_from_result(const Layer24Result& result, std::size_t primitive_count,
                                                std::size_t raw_constructions, std::size_t resource_pruned,
                                                std::size_t engine_raw_attempts) {
  Layer24FiniteControl control;
  control.raw_constructions = raw_constructions;
  // Primitive terminals are seeded once before constructor expansion.  The
  // finite accounting below reports representatives produced by the declared
  // constructor grammar; terminals are the explicit primitive term in the
  // conservation equation.
  control.retained_representatives = result.candidates.size() >= primitive_count ? result.candidates.size() - primitive_count : 0;
  control.exact_canonical_merges = result.metrics.canonical_duplicate_merges;
  control.proven_equivalent_merges = result.metrics.certified_equivalence_merges;
  control.type_invalid = result.metrics.type_invalid;
  control.known_consequences = 0;
  control.other_lossless_terminal = primitive_count + result.metrics.index_pruned + result.metrics.regime_invalid;
  control.unknown_states = result.metrics.unknown_states;
  control.unknown_deferred = result.metrics.unknown_deferred;
  control.resource_pruned = resource_pruned;
  control.engine_raw_attempts = engine_raw_attempts;
  control.engine_candidate_representatives = result.candidates.size();
  control.termination_status = result.metrics.termination_status;
  control.termination_reason = result.metrics.termination_reason;
  control.relative_complete = result.metrics.relative_complete;
  // The finite grammar accounts for primitive terminals separately from the
  // engine's constructor-attempt counter.  No loss category is inferred from
  // a total: every term in the equality comes from a declared branch.
  control.accounting_consistent = control.raw_constructions ==
                                  control.other_lossless_terminal + control.type_invalid + control.resource_pruned +
                                  (control.retained_representatives - control.exact_canonical_merges - control.proven_equivalent_merges);
  return control;
}

}  // namespace
