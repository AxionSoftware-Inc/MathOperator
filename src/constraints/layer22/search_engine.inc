// Layer 22 constraint-guided search engine.

ConstraintSynthesisResult ConstraintGuidedSynthesizer::synthesize(const Problem& problem,
                                                                  const ConstraintSearchPolicy& policy) const {
  const auto started = std::chrono::steady_clock::now();
  ConstraintSynthesisResult result;
  result.problem = problem;
  result.policy = policy;
  result.extraction = GoalRequirementExtractor{}.extract(problem);
  result.graph = result.extraction.graph;
  result.substitutions.expressions.emplace("var.layer22.goal", goal_variable(problem));

  const auto* type_requirement = find_requirement(result.extraction.constraints, RequirementKind::RequiredType);
  const auto target_type = type_requirement ? type_requirement->required_type : TypeRef::unknown();
  const auto primitives = primitive_expressions(problem.theory);
  const auto schemas = goal_schemas(result.extraction.constraints);
  std::set<std::string> seen_expressions;
  std::size_t accepted = 0;
  bool budget_ended = false;

  auto submit = [&](const std::string& schema_id, const std::string& family, const ExpressionPtr& expression,
                    Applicability applicability, const std::string& applicability_reason, std::size_t depth,
                    std::size_t cost) {
    if (!expression) return;
    if (policy.candidate_budget != 0 && accepted >= policy.candidate_budget) {
      budget_ended = true;
      result.ledger.record("BUDGET_ENDED", {}, "candidate budget stopped the construction stream");
      return;
    }
    const auto type = type_check(expression, problem.theory, problem.context);
    result.metrics.raw_constructor_attempts++;
    if (type.status == TypeCheckStatus::Invalid) {
      result.metrics.type_invalid++;
      result.ledger.record("PRUNED_TYPE", expression->id, type.reason);
      return;
    }
    if (type.status == TypeCheckStatus::Unknown) {
      result.metrics.type_unknown++;
      result.ledger.record("CONSTRAINT_UNKNOWN", expression->id, type.reason);
      return;
    }
    if (!is_type_match(type, target_type)) {
      result.metrics.pruned_type++;
      result.ledger.record("PRUNED_TYPE", expression->id, "valid expression has a different output type");
      return;
    }
    result.metrics.type_compatible_candidates++;
    ConstraintSearchState state;
    state.partial_expression = expression;
    state.constraints = result.extraction.constraints;
    state.substitutions = result.substitutions;
    state.context = problem.context;
    state.regime = problem.context.active_regime;
    state.depth = depth;
    state.cost = cost;
    ConstraintCandidate candidate = make_candidate(problem, result.extraction.constraints, policy, schema_id, family,
                                                    expression, type, applicability, state);
    if (!seen_expressions.insert(expression->canonical()).second) {
      result.metrics.quotient_merges++;
      result.ledger.record("CANONICAL_EQUIVALENT_MERGE", candidate.id, "identical structural expression already retained");
      return;
    }
    if (candidate.classification == SolutionClass::NoMatch) {
      result.metrics.hard_constraint_prunes++;
      const auto* property = find_property(result.extraction.constraints, "commutator_form");
      if (property && has_status(candidate.observations, ConstraintStatus::Violated)) result.metrics.pruned_property++;
      result.ledger.record("PRUNED_PROPERTY", candidate.id, "a required hard property was violated");
      result.candidates.push_back(std::move(candidate));
      return;
    }
    if (candidate.classification == SolutionClass::UnsupportedConstraintLanguage) {
      result.metrics.unsupported_constraints++;
      result.ledger.record("CONSTRAINT_UNSUPPORTED", candidate.id, "unsupported exact property language is visible, not false");
      if (!candidate.retained) {
        result.candidates.push_back(std::move(candidate));
        return;
      }
    }
    if (candidate.classification == SolutionClass::StructuralWithOpenConstraints) {
      result.metrics.unknown_branches++;
      result.ledger.record("RETAINED_OPEN", candidate.id, "UNKNOWN property retained under explicit policy");
    }
    if (candidate.classification == SolutionClass::ExactConstraintSatisfaction)
      result.metrics.exact_constraint_compatible++;
    if (candidate.retained) {
      ++accepted;
      result.metrics.retained_equivalence_classes++;
      result.metrics.final_structural_candidates++;
      if (candidate.classification == SolutionClass::ExactConstraintSatisfaction) ++result.metrics.final_exact_candidates;
      if (candidate.classification == SolutionClass::StructuralWithOpenConstraints ||
          candidate.classification == SolutionClass::UnsupportedConstraintLanguage)
        ++result.metrics.final_open_candidates;
      result.ledger.record(candidate.classification == SolutionClass::ExactConstraintSatisfaction ? "RETAINED_EXACT" : "RETAINED_OPEN",
                           candidate.id, applicability_reason);
    }
    result.candidates.push_back(std::move(candidate));
    result.metrics.peak_frontier = std::max(result.metrics.peak_frontier, result.metrics.final_structural_candidates);
  };

  // Atlas primitives are candidate leaves.  They are deliberately evaluated
  // against constraints too: a same-type primitive must not bypass a goal
  // property merely because it existed before synthesis.
  for (const auto& primitive : primitives) {
    if (budget_ended) break;
    submit("atlas.primitive", "ATLAS_PRIMITIVE", primitive, Applicability::Applicable, "primitive leaf", 0, 0);
  }

  auto try_schema = [&](const ConstructorSchema& schema, const std::vector<ExpressionPtr>& children,
                        const std::vector<TypeCheckResult>& child_types, std::size_t depth, std::size_t cost) {
    if (budget_ended || !enabled_schema(schema, policy)) return;
    result.metrics.raw_constructor_attempts++;
    const auto applicability = ConstructorApplicabilityEngine{}.evaluate(schema, problem.theory, problem.context,
                                                                          target_type, result.extraction.constraints, child_types);
    if (applicability.status == Applicability::Inapplicable) {
      result.metrics.branches_avoided_before_child_expansion++;
      result.metrics.hard_constraint_prunes++;
      if (applicability.reason.find("type") != std::string::npos) ++result.metrics.pruned_type;
      else if (applicability.reason.find("regime") != std::string::npos) ++result.metrics.pruned_regime;
      else ++result.metrics.pruned_property;
      result.ledger.record(applicability.reason.find("type") != std::string::npos ? "PRUNED_TYPE" : "PRUNED_PROPERTY",
                           schema.id, applicability.reason);
      return;
    }
    if (applicability.status == Applicability::Unknown) {
      result.metrics.unknown_branches++;
      if (!policy.retain_unknown) {
        result.ledger.record("CONSTRAINT_UNKNOWN", schema.id, applicability.reason);
        return;
      }
    }
    if (policy.record_graph) {
      const auto propagated = ConstraintPropagator{}.propagate(schema, result.extraction.constraints, child_types,
                                                               problem.context, problem.context.active_regime);
      for (const auto& child_constraint : propagated.child_constraints.constraints)
        result.graph.add_derived(child_constraint, schema.id, "backward-constructor-propagation");
    }
    const auto expression = construct_expression(schema, children);
    submit(schema.id, schema_family(schema), expression, applicability.status, applicability.reason, depth, cost);
  };

  for (const auto& schema : schemas) {
    if (budget_ended) break;
    if (schema.family == ConstructorFamily::IndexedInstantiation) continue;
    if (schema.arity == 1) {
      for (const auto& child : primitives) {
        if (budget_ended) break;
        const auto child_type = type_check(child, problem.theory, problem.context);
        try_schema(schema, {child}, {child_type}, 1, schema.construction_cost);
      }
    } else if (schema.arity == 2) {
      for (const auto& left : primitives) {
        for (const auto& right : primitives) {
          if (budget_ended) break;
          const auto left_type = type_check(left, problem.theory, problem.context);
          const auto right_type = type_check(right, problem.theory, problem.context);
          try_schema(schema, {left, right}, {left_type, right_type}, 1, schema.construction_cost);
        }
      }
    }
  }

  result.termination_status = budget_ended ? "BUDGET_ENDED" : termination_for(result);
  result.termination_reason = budget_ended ? "explicit candidate budget ended before all schema applications were processed"
                                            : (result.metrics.unsupported_constraints ? "unsupported property decisions remain explicit"
                                                                                     : "all legal Layer-22 schema applications were processed");
  if (result.metrics.unsupported_constraints != 0) {
    result.status = "UNSUPPORTED_CONSTRAINT_LANGUAGE";
    result.status_reason = "unsupported constraints were preserved and never converted into false";
  } else if (result.metrics.final_exact_candidates != 0) {
    result.status = "EXACT_CONSTRAINT_SATISFACTION";
    result.status_reason = "one or more candidates satisfy every supported requirement";
  } else if (result.metrics.final_open_candidates != 0) {
    result.status = "STRUCTURAL_WITH_OPEN_CONSTRAINTS";
    result.status_reason = "candidates remain but at least one required property is UNKNOWN";
  } else if (!result.extraction.constraints.has_non_type_requirement() && result.metrics.type_compatible_candidates != 0) {
    result.status = "TYPE_ONLY_MATCH";
    result.status_reason = "the goal supplies no property beyond type and definedness";
  } else {
    result.status = "NO_MATCH";
    result.status_reason = "no retained candidate satisfies the supported constraints";
  }
  result.metrics.runtime_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  return result;
}

