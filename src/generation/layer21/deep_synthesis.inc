// Layer 21.1 demand-driven multi-step synthesis.
//
// This path deliberately remains separate from the v1 shallow synthesizer.
// It reuses the existing constructor catalog, type checker, quotient engine,
// proof planner, and verification orchestrator; the only new search state is
// a bounded index of generated typed expressions.

namespace {

struct DeepSignature {
  std::string domain;
  std::string codomain;

  std::string key() const { return domain + "->" + codomain; }
};

DeepSignature deep_signature(const TypeRef& type) {
  return {type_domain(type), type_codomain(type)};
}

bool valid_deep_signature(const DeepSignature& signature) {
  return !signature.domain.empty() && !signature.codomain.empty();
}

bool same_deep_signature(const DeepSignature& left, const DeepSignature& right) {
  return left.domain == right.domain && left.codomain == right.codomain;
}

std::vector<std::string> deep_type_universe(const Problem& problem, const DeepSignature& target) {
  std::set<std::string> names;
  if (!target.domain.empty()) names.insert(target.domain);
  if (!target.codomain.empty()) names.insert(target.codomain);
  for (const auto& [id, declaration] : problem.theory.operators) {
    (void)id;
    const auto domain = declaration.domain.canonical();
    const auto codomain = declaration.codomain.canonical();
    if (!domain.empty()) names.insert(domain);
    if (!codomain.empty()) names.insert(codomain);
  }
  return {names.begin(), names.end()};
}

void expand_deep_demands(const DeepSignature& signature, std::size_t remaining,
                         const std::vector<std::string>& type_universe,
                         std::vector<std::set<std::string>>& demands,
                         std::set<std::string>& expanded, std::size_t& expansions,
                         bool allow_adjoint, bool allow_inverse) {
  if (remaining >= demands.size() || !valid_deep_signature(signature)) return;
  const auto demand_key = std::to_string(remaining) + "|" + signature.key();
  if (!demands[remaining].insert(signature.key()).second) return;
  if (!expanded.insert(demand_key).second) return;
  ++expansions;
  if (remaining == 0) return;
  for (const auto& middle : type_universe) {
    expand_deep_demands({signature.domain, middle}, remaining - 1, type_universe,
                        demands, expanded, expansions, allow_adjoint, allow_inverse);
    expand_deep_demands({middle, signature.codomain}, remaining - 1, type_universe,
                        demands, expanded, expansions, allow_adjoint, allow_inverse);
  }
  if (allow_adjoint)
    expand_deep_demands({signature.codomain, signature.domain}, remaining - 1, type_universe,
                        demands, expanded, expansions, allow_adjoint, allow_inverse);
  if (allow_inverse)
    expand_deep_demands({signature.codomain, signature.domain}, remaining - 1, type_universe,
                        demands, expanded, expansions, allow_adjoint, allow_inverse);
}

bool demanded_at_depth(const DeepSignature& signature, std::size_t depth,
                       std::size_t max_depth,
                       const std::vector<std::set<std::string>>& demands) {
  if (!valid_deep_signature(signature) || depth > max_depth) return false;
  const auto remaining_limit = max_depth - depth;
  for (std::size_t remaining = 0; remaining <= remaining_limit && remaining < demands.size(); ++remaining)
    if (demands[remaining].contains(signature.key())) return true;
  return false;
}

std::vector<ProofObligation> deep_child_obligations(
    const ExpressionPtr& expression,
    const std::map<std::string, ConstructorApplication>& applications) {
  if (!expression) return {};
  const auto found = applications.find(expression_key(expression));
  if (found == applications.end()) return {};
  return found->second.obligations;
}

void append_unique_obligations(std::vector<ProofObligation>& target,
                               const std::vector<ProofObligation>& additions) {
  std::set<std::string> seen;
  for (const auto& item : target) seen.insert(item.id);
  for (const auto& item : additions)
    if (seen.insert(item.id).second) target.push_back(item);
}

}  // namespace

SynthesisResult Layer21Synthesizer::synthesize_deep(const Problem& problem,
                                                    const DeepSynthesisPolicy& deep_policy) const {
  const auto started = std::chrono::steady_clock::now();
  const auto& policy = deep_policy.grammar;
  SynthesisResult result;
  result.problem = problem;
  result.policy = policy;
  result.schemas = ConstructorCatalog::schemas_for(policy);
  result.target_type = goal_type(problem).canonical();
  result.deep.enabled = true;

  const auto target = goal_type(problem);
  const auto target_signature = deep_signature(target);
  const auto type_universe = deep_type_universe(problem, target_signature);
  std::vector<std::set<std::string>> demands(policy.max_depth + 1);
  std::set<std::string> expanded_demands;
  const bool allow_adjoint = std::any_of(result.schemas.begin(), result.schemas.end(), [](const auto& item) {
    return item.family == ConstructorFamily::Adjoint;
  });
  const bool allow_inverse = std::any_of(result.schemas.begin(), result.schemas.end(), [](const auto& item) {
    return item.family == ConstructorFamily::InverseCandidate;
  });
  expand_deep_demands(target_signature, policy.max_depth, type_universe, demands,
                      expanded_demands, result.deep.demand_expansions, allow_adjoint, allow_inverse);

  result.deep.primitives_total = problem.theory.operators.size();
  result.deep.constructors_considered = result.schemas.size();

  std::vector<InternalState> states;
  std::map<std::string, std::vector<std::size_t>> by_domain;
  std::map<std::string, std::vector<std::size_t>> by_codomain;
  std::map<std::string, std::vector<std::size_t>> by_signature;
  std::map<std::string, ConstructorApplication> applications_by_expression;
  std::vector<search::Construction> constructions;
  std::map<std::string, ConstructorApplication> applications_by_construction;
  std::set<std::string> seen_expression;
  std::uint64_t ordinal = 0;
  bool budget_ended = false;
  bool incomplete_unknown = false;
  std::size_t generated_states = 0;

  const auto schema = [&](ConstructorFamily family, const std::string& suffix = {}) -> const ConstructorSchema* {
    for (const auto& item : result.schemas)
      if (item.family == family && (suffix.empty() || item.id.find(suffix) != std::string::npos)) return &item;
    return nullptr;
  };

  auto index_state = [&](std::size_t index) {
    const auto& state = states[index];
    if (state.application.type.status != TypeCheckStatus::Valid) return;
    const auto signature = deep_signature(state.application.type.type);
    if (!valid_deep_signature(signature)) return;
    by_domain[signature.domain].push_back(index);
    by_codomain[signature.codomain].push_back(index);
    by_signature[signature.key()].push_back(index);
  };

  auto retain_state = [&](ConstructorApplication application, bool generated) -> bool {
    if (!application.expression || application.type.status != TypeCheckStatus::Valid) return false;
    const auto expression_key_value = expression_key(application.expression);
    if (!seen_expression.insert(expression_key_value).second) {
      result.accounting.ledger.record({application.id, application.schema_id,
                                       ConstructorLedgerReason::ConstructorDuplicate,
                                       application.precondition, "canonical generated expression already seen"},
                                      policy.retain_ledger_records);
      return false;
    }
    if (generated && deep_policy.max_generated_states > 0 &&
        generated_states >= deep_policy.max_generated_states) {
      ++result.deep.generated_state_budget_pruned;
      result.accounting.ledger.record({application.id, application.schema_id,
                                       ConstructorLedgerReason::ConstructorBudget,
                                       application.precondition, "maximum generated intermediate-state budget reached"},
                                      policy.retain_ledger_records);
      budget_ended = true;
      return false;
    }
    if (deep_policy.max_frontier > 0 && states.size() >= deep_policy.max_frontier) {
      ++result.deep.frontier_budget_pruned;
      result.accounting.ledger.record({application.id, application.schema_id,
                                       ConstructorLedgerReason::ConstructorBudget,
                                       application.precondition, "maximum deep frontier reached"},
                                      policy.retain_ledger_records);
      budget_ended = true;
      return false;
    }
    const auto construction = make_construction(application, ordinal++);
    applications_by_construction[construction.id] = application;
    applications_by_expression[expression_key_value] = application;
    states.push_back({application, construction});
    constructions.push_back(construction);
    index_state(states.size() - 1);
    result.deep.peak_frontier = std::max(result.deep.peak_frontier, states.size());
    result.deep.indexed_states = states.size();
    if (generated) {
      ++generated_states;
      ++result.deep.generated_intermediate_states;
    }
    return true;
  };

  for (const auto& [id, declaration] : problem.theory.operators) {
    if (declaration.indexed()) {
      const auto* indexed_schema = schema(ConstructorFamily::IndexedInstantiation);
      for (const auto& index : family_indices(declaration)) {
        const auto expression = Expression::indexed_operator_reference(id, {index});
        auto application = indexed_schema
                               ? apply_schema(*indexed_schema, {Expression::operator_reference(id)}, {index}, problem, 0,
                                              indexed_schema->construction_cost)
                               : primitive_application(declaration, expression, problem);
        application.depth = 0;
        application.cost = indexed_schema ? indexed_schema->construction_cost : 0;
        application.refresh_id();
        if (application.type.status == TypeCheckStatus::Valid &&
            demanded_at_depth(deep_signature(application.type.type), 0, policy.max_depth, demands)) {
          ++result.deep.primitives_type_slice;
          ++result.deep.primitives_relevant_slice;
          retain_state(std::move(application), false);
        }
      }
    } else if (declaration.parameter_names.empty()) {
      const auto expression = Expression::operator_reference(id);
      auto application = primitive_application(declaration, expression, problem);
      application.depth = 0;
      application.cost = 0;
      application.refresh_id();
      if (application.type.status == TypeCheckStatus::Valid &&
          demanded_at_depth(deep_signature(application.type.type), 0, policy.max_depth, demands)) {
        ++result.deep.primitives_type_slice;
        ++result.deep.primitives_relevant_slice;
        retain_state(std::move(application), false);
      }
    }
  }
  // Layer 21 has only typed semantic inputs; Layer 23 supplies the richer
  // property/relation slice.  The type-admitted slice is therefore the
  // conservative semantic slice for this legacy-compatible path.
  result.deep.primitives_semantic_slice = result.deep.primitives_type_slice;

  auto add_generated = [&](const ConstructorSchema& constructor_schema,
                           const std::vector<ExpressionPtr>& children,
                           const std::vector<IndexTerm>& indices,
                           std::size_t depth, std::size_t cost,
                           const std::string& inverse_kind) {
    if (budget_ended) return;
    ++result.deep.constructor_attempts;
    result.deep.constructors_attempted = result.deep.constructor_attempts;
    ++result.accounting.raw_constructor_applications;
    result.deep.maximum_depth_reached = std::max(result.deep.maximum_depth_reached, depth);
    if (depth > policy.max_depth || cost > policy.max_cost) {
      result.accounting.ledger.record({"", constructor_schema.id,
                                       ConstructorLedgerReason::ConstructorDepthLimit,
                                       PreconditionStatus::Unknown, "deep depth/cost scope limit"},
                                      policy.retain_ledger_records);
      return;
    }
    auto application = apply_schema(constructor_schema, children, indices, problem, depth, cost, inverse_kind);
    ++result.accounting.type_valid;
    if (application.type.status == TypeCheckStatus::Invalid) {
      --result.accounting.type_valid;
      ++result.accounting.type_invalid;
      result.accounting.ledger.record({application.id, constructor_schema.id,
                                       ConstructorLedgerReason::ConstructorTypeInvalid,
                                       application.precondition, application.precondition_reason},
                                      policy.retain_ledger_records);
      return;
    }
    if (application.type.status == TypeCheckStatus::Unknown) {
      --result.accounting.type_valid;
      ++result.accounting.type_unknown;
      result.accounting.ledger.record({application.id, constructor_schema.id,
                                       ConstructorLedgerReason::ConstructorPreconditionUnknown,
                                       application.precondition, "generated expression type remains UNKNOWN"},
                                      policy.retain_ledger_records);
      ++result.deep.unknown_deferred;
      incomplete_unknown = true;
      return;
    }
    if (application.precondition == PreconditionStatus::Invalid) {
      ++result.accounting.precondition_invalid;
      result.accounting.ledger.record({application.id, constructor_schema.id,
                                       ConstructorLedgerReason::ConstructorRegimeInvalid,
                                       application.precondition, application.precondition_reason},
                                      policy.retain_ledger_records);
      return;
    }
    if (application.precondition == PreconditionStatus::Unknown) {
      ++result.accounting.precondition_unknown;
      if (!policy.allow_unknown_goal_candidates ||
          (deep_policy.max_unknown_states > 0 &&
           result.deep.unknown_retained >= deep_policy.max_unknown_states)) {
        ++result.deep.unknown_deferred;
        incomplete_unknown = true;
        result.accounting.ledger.record({application.id, constructor_schema.id,
                                         ConstructorLedgerReason::ConstructorPreconditionUnknown,
                                         application.precondition, "UNKNOWN prerequisite deferred by explicit bound"},
                                        policy.retain_ledger_records);
        return;
      }
      ++result.deep.unknown_retained;
      incomplete_unknown = true;
    } else {
      ++result.accounting.precondition_valid;
    }
    const auto signature = deep_signature(application.type.type);
    if (!demanded_at_depth(signature, depth, policy.max_depth, demands)) {
      result.accounting.ledger.record({application.id, constructor_schema.id,
                                       ConstructorLedgerReason::ConstructorDemandPruned,
                                       application.precondition, "output signature is outside recursive backward demand index"},
                                      policy.retain_ledger_records);
      return;
    }
    auto own_obligation = make_obligation("constructor.application",
                                          constructor_schema.id + " depth=" + std::to_string(depth),
                                          problem.context, problem.context.active_regime, application.expression);
    application.obligations.push_back(std::move(own_obligation));
    for (const auto& child : children)
      append_unique_obligations(application.obligations,
                                deep_child_obligations(child, applications_by_expression));
    application.refresh_id();
    if (retain_state(std::move(application), true))
      result.accounting.ledger.record({states.back().application.id, constructor_schema.id,
                                       ConstructorLedgerReason::ConstructorRetained,
                                       states.back().application.precondition,
                                       "generated expression indexed for subsequent constructor reuse"},
                                      policy.retain_ledger_records);
  };

  for (std::size_t depth = 1; depth <= policy.max_depth && !budget_ended; ++depth) {
    const auto snapshot = states.size();
    const auto composition_schema = schema(ConstructorFamily::Composition);
    if (composition_schema) {
      for (std::size_t outer_index = 0; outer_index < snapshot && !budget_ended; ++outer_index) {
        const auto outer_application = states[outer_index].application;
        if (outer_application.type.status != TypeCheckStatus::Valid) continue;
        const auto outer_signature = deep_signature(outer_application.type.type);
        const auto inner_candidates = by_codomain.find(outer_signature.domain);
        if (inner_candidates == by_codomain.end()) continue;
        const auto inner_indices = inner_candidates->second;
        for (const auto inner_index : inner_indices) {
          if (inner_index >= snapshot || budget_ended) continue;
          const auto inner_application = states[inner_index].application;
          const auto inner_signature = deep_signature(inner_application.type.type);
          if (!same_deep_signature({inner_signature.codomain, outer_signature.codomain},
                                   {outer_signature.domain, outer_signature.codomain})) continue;
          if (1 + std::max(outer_application.depth, inner_application.depth) != depth) continue;
          const DeepSignature output{inner_signature.domain, outer_signature.codomain};
          if (!demanded_at_depth(output, depth, policy.max_depth, demands)) continue;
          if (outer_application.depth > 0 || inner_application.depth > 0) ++result.deep.intermediate_reuses;
          add_generated(*composition_schema,
                        {outer_application.expression, inner_application.expression}, {}, depth,
                        outer_application.cost + inner_application.cost + composition_schema->construction_cost, {});
        }
      }
    }

    const auto adjoint_schema = schema(ConstructorFamily::Adjoint);
    if (adjoint_schema) {
      const auto snapshot = states.size();
      for (std::size_t child_index = 0; child_index < snapshot && !budget_ended; ++child_index) {
        const auto child_application = states[child_index].application;
        if (child_application.depth + 1 != depth || child_application.type.status != TypeCheckStatus::Valid) continue;
        const auto child_signature = deep_signature(child_application.type.type);
        if (!demanded_at_depth({child_signature.codomain, child_signature.domain}, depth, policy.max_depth, demands)) continue;
        add_generated(*adjoint_schema, {child_application.expression}, {}, depth,
                      child_application.cost + adjoint_schema->construction_cost, {});
      }
    }

    for (const auto* inverse_schema : {schema(ConstructorFamily::InverseCandidate, "inverse.left"),
                                       schema(ConstructorFamily::InverseCandidate, "inverse.right"),
                                       schema(ConstructorFamily::InverseCandidate, "two-sided")}) {
      if (!inverse_schema) continue;
      const auto snapshot = states.size();
      for (std::size_t child_index = 0; child_index < snapshot && !budget_ended; ++child_index) {
        const auto child_application = states[child_index].application;
        if (child_application.depth + 1 != depth || child_application.type.status != TypeCheckStatus::Valid) continue;
        const auto child_signature = deep_signature(child_application.type.type);
        if (!demanded_at_depth({child_signature.codomain, child_signature.domain}, depth, policy.max_depth, demands)) continue;
        add_generated(*inverse_schema, {child_application.expression}, {}, depth,
                      child_application.cost + inverse_schema->construction_cost,
                      inverse_kind_for_schema(inverse_schema->family, inverse_schema->id));
      }
    }

    const auto commutator_schema = schema(ConstructorFamily::Commutator);
    if (commutator_schema) {
      const auto snapshot = states.size();
      for (std::size_t left_index = 0; left_index < snapshot && !budget_ended; ++left_index) {
        const auto left_application = states[left_index].application;
        if (left_application.type.status != TypeCheckStatus::Valid) continue;
        const auto left_signature = deep_signature(left_application.type.type);
        if (left_signature.domain != left_signature.codomain) continue;
        const auto matching = by_signature.find(left_signature.key());
        if (matching == by_signature.end()) continue;
        const auto matching_indices = matching->second;
        for (const auto right_index : matching_indices) {
          if (right_index >= snapshot || budget_ended) continue;
          const auto right_application = states[right_index].application;
          if (1 + std::max(left_application.depth, right_application.depth) != depth) continue;
          if (!demanded_at_depth(left_signature, depth, policy.max_depth, demands)) continue;
          add_generated(*commutator_schema, {left_application.expression, right_application.expression}, {}, depth,
                        left_application.cost + right_application.cost + commutator_schema->construction_cost, {});
        }
      }
    }
    result.deep.peak_frontier = std::max(result.deep.peak_frontier, states.size());
  }

  for (const auto& level : demands) result.deep.demand_signatures += level.size();
  auto quotient_scope = problem.scope.quotient_scope;
  quotient_scope.allowed_construction_kinds.clear();
  quotient_scope.allowed_construction_kinds.push_back("atlas.primitive");
  for (const auto& constructor_schema : result.schemas) quotient_scope.allowed_construction_kinds.push_back(constructor_schema.id);
  quotient_scope.grammar_id = "layer21-deep-constructor-grammar-v2.1";
  quotient_scope.max_depth = policy.max_depth;
  quotient_scope.frontier_budget = deep_policy.max_frontier;
  quotient_scope.candidate_budget = 0;
  quotient_scope.refresh_id();
  result.quotient = search::QuotientSearchEngine{}.run(problem.theory, problem.context, quotient_scope, constructions);
  result.accounting.quotient_merges = result.quotient.metrics.lossless_reductions;
  result.accounting.retained_classes = result.quotient.metrics.retained_classes;
  result.accounting.unresolved += result.quotient.metrics.unresolved_candidates;
  result.accounting.peak_frontier = std::max(result.accounting.peak_frontier,
                                             result.quotient.metrics.peak_retained_frontier);
  if (result.quotient.termination == search::TerminationStatus::IncompleteUnknown) incomplete_unknown = true;

  for (const auto& equivalence_class : result.quotient.classes) {
    if (equivalence_class.type_status != TypeCheckStatus::Valid || equivalence_class.type != target) continue;
    const auto found = applications_by_construction.find(equivalence_class.representative.id);
    if (found == applications_by_construction.end() || found->second.origin == CandidateOrigin::AtlasPrimitive) continue;
    GeneratedOperator generated;
    generated.application = found->second;
    generated.construction = equivalence_class.representative;
    generated.quotient_class = equivalence_class;
    generated.atlas_status = "GENERATED_EXPRESSION";
    generated.equivalence_status = "UNRESOLVED_EQUIVALENCE";
    result.candidates.push_back(std::move(generated));
  }
  std::sort(result.candidates.begin(), result.candidates.end(), [](const auto& left, const auto& right) {
    return left.application.expression->canonical() < right.application.expression->canonical();
  });
  result.accounting.retained_candidates = result.candidates.size();
  for (const auto& candidate : result.candidates) {
    const auto bundle = make_bundle(problem, candidate.application);
    result.accounting.proof_open += bundle.proof_plan.accounting.open + bundle.proof_plan.accounting.unknown;
    result.accounting.proof_unsupported += bundle.proof_plan.accounting.unsupported;
    result.result_bundles.push_back(bundle);
  }

  result.accounting.relative_complete = !budget_ended && !incomplete_unknown;
  if (budget_ended) {
    result.accounting.termination_status = "BUDGET_ENDED";
    result.accounting.termination_reason = "deep generated-state or frontier budget ended the search";
    result.status = "BUDGET_ENDED";
    result.status_reason = result.accounting.termination_reason;
  } else if (incomplete_unknown) {
    result.accounting.termination_status = "INCOMPLETE_UNKNOWN";
    result.accounting.termination_reason = "UNKNOWN intermediate prerequisites were retained or deferred explicitly";
    result.status = result.candidates.empty() ? "INCOMPLETE_UNKNOWN" : "SOLUTION_FOUND_IN_INCOMPLETE_SEARCH";
    result.status_reason = result.accounting.termination_reason;
  } else if (!result.candidates.empty()) {
    result.accounting.termination_status = "EXHAUSTED_RELATIVE_SPACE";
    result.accounting.termination_reason = "recursive type-demand stream exhausted under the recorded scope";
    result.status = result.candidates.size() > 1 ? "MULTIPLE_STRUCTURAL_SOLUTIONS" : "SOLVED_STRUCTURALLY";
    result.status_reason = "goal-compatible multi-step representatives retained after Layer-16 quotient";
  } else {
    result.accounting.termination_status = "EXHAUSTED_RELATIVE_SPACE";
    result.accounting.termination_reason = "no goal-compatible representative remained in the demand-indexed grammar";
    result.status = "NO_SOLUTION_IN_RELATIVE_SPACE";
    result.status_reason = result.accounting.termination_reason;
  }
  result.deep.termination_status = result.accounting.termination_status;
  result.deep.termination_reason = result.accounting.termination_reason;
  result.accounting.runtime_ms = std::chrono::duration<double, std::milli>(
      std::chrono::steady_clock::now() - started).count();
  return result;
}
