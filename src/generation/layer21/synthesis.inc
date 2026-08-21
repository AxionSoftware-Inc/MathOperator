// Layer 21 synthesis and accounting engine.
SynthesisResult Layer21Synthesizer::synthesize(const Problem& problem, const ConstructorGrammarPolicy& policy) const {
  const auto started = std::chrono::steady_clock::now();
  SynthesisResult result;
  result.problem = problem;
  result.policy = policy;
  result.schemas = ConstructorCatalog::schemas_for(policy);
  result.target_type = goal_type(problem).canonical();
  const auto target = goal_type(problem);
  std::vector<InternalState> states;
  std::vector<search::Construction> constructions;
  std::map<std::string, ConstructorApplication> applications_by_construction;
  std::set<std::string> seen_expression;
  std::uint64_t ordinal = 0;

  for (const auto& [id, declaration] : problem.theory.operators) {
    if (declaration.indexed()) {
      const auto* indexed_schema = find_schema(result.schemas, "layer21.schema.indexed-instantiation.v1");
      for (const auto& index : family_indices(declaration)) {
        const auto expression = Expression::indexed_operator_reference(id, {index});
        auto application = indexed_schema
                                ? apply_schema(*indexed_schema, {Expression::operator_reference(id)}, {index}, problem, 0,
                                               indexed_schema->construction_cost)
                                : primitive_application(declaration, expression, problem);
        if (indexed_schema) {
          ++result.accounting.raw_constructor_applications;
          if (application.type.status == TypeCheckStatus::Valid) ++result.accounting.type_valid;
          if (application.precondition == PreconditionStatus::Valid) ++result.accounting.precondition_valid;
        }
        application.depth = 0;
        application.cost = indexed_schema ? indexed_schema->construction_cost : 0;
        if (application.type.status == TypeCheckStatus::Valid && seen_expression.insert(expression_key(expression)).second) {
          auto construction = make_construction(application, ordinal++);
          applications_by_construction[construction.id] = application;
          states.push_back({application, construction});
          constructions.push_back(construction);
          result.accounting.ledger.record({application.id, indexed_schema ? indexed_schema->id : "atlas.primitive",
                                           ConstructorLedgerReason::ConstructorRetained, application.precondition,
                                           "indexed family instance entered Layer-16 quotient stream"},
                                          policy.retain_ledger_records);
        }
      }
    } else if (declaration.parameter_names.empty()) {
      const auto expression = Expression::operator_reference(id);
      auto application = primitive_application(declaration, expression, problem);
      application.depth = 0;
      application.cost = 0;
      if (application.type.status == TypeCheckStatus::Valid && seen_expression.insert(expression_key(expression)).second) {
        auto construction = make_construction(application, ordinal++);
        applications_by_construction[construction.id] = application;
        states.push_back({application, construction});
        constructions.push_back(construction);
      }
    }
  }

  bool budget_ended = false;
  std::size_t accepted_generated = 0;
  const auto schema = [&](ConstructorFamily family, const std::string& suffix = {}) -> const ConstructorSchema* {
    for (const auto& item : result.schemas)
      if (item.family == family && (suffix.empty() || item.id.find(suffix) != std::string::npos)) return &item;
    return nullptr;
  };
  auto add_application = [&](const ConstructorSchema& constructor_schema,
                                   const std::vector<ExpressionPtr>& children,
                                   const std::vector<IndexTerm>& indices,
                                   std::size_t depth, std::size_t cost,
                                   const std::string& inverse_kind) mutable {
    if (budget_ended) return;
    ++result.accounting.raw_constructor_applications;
    if (policy.candidate_budget != 0 && accepted_generated >= policy.candidate_budget) {
      ++result.accounting.budget_pruned;
      result.accounting.ledger.record({"", constructor_schema.id, ConstructorLedgerReason::ConstructorBudget,
                                       PreconditionStatus::Unknown, "candidate budget ended constructor stream"}, policy.retain_ledger_records);
      budget_ended = true;
      return;
    }
    if (depth > policy.max_depth || cost > policy.max_cost) {
      result.accounting.ledger.record({"", constructor_schema.id, ConstructorLedgerReason::ConstructorDepthLimit,
                                       PreconditionStatus::Unknown, "depth/cost scope limit"}, policy.retain_ledger_records);
      return;
    }
    auto application = apply_schema(constructor_schema, children, indices, problem, depth, cost, inverse_kind);
    for (const auto& child : children) {
      if (!child) continue;
      const auto child_key = expression_key(child);
      for (const auto& state : states) {
        if (expression_key(state.application.expression) != child_key) continue;
        application.obligations.insert(application.obligations.end(), state.application.obligations.begin(),
                                        state.application.obligations.end());
        break;
      }
    }
    if (application.type.status == TypeCheckStatus::Valid) ++result.accounting.type_valid;
    else if (application.type.status == TypeCheckStatus::Invalid) ++result.accounting.type_invalid;
    else ++result.accounting.type_unknown;
    if (application.precondition == PreconditionStatus::Valid) ++result.accounting.precondition_valid;
    else if (application.precondition == PreconditionStatus::Invalid) ++result.accounting.precondition_invalid;
    else ++result.accounting.precondition_unknown;
    if (application.type.status == TypeCheckStatus::Invalid || application.precondition == PreconditionStatus::Invalid) {
      result.accounting.ledger.record({application.id, constructor_schema.id,
                                       application.type.status == TypeCheckStatus::Invalid ? ConstructorLedgerReason::ConstructorTypeInvalid
                                                                                           : ConstructorLedgerReason::ConstructorRegimeInvalid,
                                       application.precondition, application.precondition_reason}, policy.retain_ledger_records);
      return;
    }
    if (application.precondition == PreconditionStatus::Unknown &&
        (policy.mode == GrammarMode::OpenDiscovery || !policy.allow_unknown_goal_candidates)) {
      ++result.accounting.unresolved;
      result.accounting.ledger.record({application.id, constructor_schema.id, ConstructorLedgerReason::ConstructorPreconditionUnknown,
                                       application.precondition, application.precondition_reason}, policy.retain_ledger_records);
      return;
    }
    if (!application.expression || !seen_expression.insert(expression_key(application.expression)).second) {
      result.accounting.ledger.record({application.id, constructor_schema.id, ConstructorLedgerReason::ConstructorDuplicate,
                                       application.precondition, "canonical generated expression already seen"}, policy.retain_ledger_records);
      return;
    }
    auto construction = make_construction(application, ordinal++);
    applications_by_construction[construction.id] = application;
    states.push_back({application, construction});
    constructions.push_back(construction);
    ++accepted_generated;
    result.accounting.proof_obligations += application.obligations.size();
    result.accounting.ledger.record({application.id, constructor_schema.id, ConstructorLedgerReason::ConstructorRetained,
                                     application.precondition, "generated candidate entered Layer-16 quotient stream"}, policy.retain_ledger_records);
  };

  for (std::size_t depth = 1; depth <= policy.max_depth && !budget_ended; ++depth) {
    const auto snapshot = states;
    const auto composition_schema = schema(ConstructorFamily::Composition);
    const auto adjoint_schema = schema(ConstructorFamily::Adjoint);
    const auto left_inverse_schema = schema(ConstructorFamily::InverseCandidate, "inverse.left");
    const auto right_inverse_schema = schema(ConstructorFamily::InverseCandidate, "inverse.right");
    const auto two_sided_schema = schema(ConstructorFamily::InverseCandidate, "two-sided");
    const auto commutator_schema = schema(ConstructorFamily::Commutator);
    const auto conjugation_schema = schema(ConstructorFamily::Conjugation);
    if (composition_schema) {
      for (const auto& outer : snapshot) for (const auto& inner : snapshot) {
        if (1 + std::max(outer.application.depth, inner.application.depth) != depth) continue;
        if (policy.mode == GrammarMode::GoalDirectedSynthesis &&
            (outer.application.type.status != TypeCheckStatus::Valid || inner.application.type.status != TypeCheckStatus::Valid ||
             type_domain(inner.application.type.type) != type_domain(target) ||
             type_codomain(outer.application.type.type) != type_codomain(target)))
          continue;
        add_application(*composition_schema, {outer.application.expression, inner.application.expression}, {}, depth,
                        outer.application.cost + inner.application.cost + composition_schema->construction_cost, {});
      }
    }
    if (adjoint_schema) for (const auto& child : snapshot)
      if (child.application.depth + 1 == depth &&
          (policy.mode == GrammarMode::OpenDiscovery ||
           output_type_can_match(ConstructorFamily::Adjoint, child.application.type,
                                 TypeCheckResult{TypeCheckStatus::Unknown, TypeRef::unknown(), {}}, target)))
        add_application(*adjoint_schema, {child.application.expression}, {}, depth,
                        child.application.cost + adjoint_schema->construction_cost, {});
    for (const auto* inverse_schema : {left_inverse_schema, right_inverse_schema, two_sided_schema}) {
      if (!inverse_schema) continue;
      for (const auto& child : snapshot)
        if (child.application.depth + 1 == depth &&
            (policy.mode == GrammarMode::OpenDiscovery ||
             output_type_can_match(ConstructorFamily::InverseCandidate, child.application.type,
                                   TypeCheckResult{TypeCheckStatus::Unknown, TypeRef::unknown(), {}}, target)))
          add_application(*inverse_schema, {child.application.expression}, {}, depth,
                          child.application.cost + inverse_schema->construction_cost,
                          inverse_kind_for_schema(inverse_schema->family, inverse_schema->id));
    }
    if (commutator_schema) for (const auto& left : snapshot) for (const auto& right : snapshot)
      if (1 + std::max(left.application.depth, right.application.depth) == depth &&
          (policy.mode == GrammarMode::OpenDiscovery ||
           output_type_can_match(ConstructorFamily::Commutator, left.application.type, right.application.type, target)))
        add_application(*commutator_schema, {left.application.expression, right.application.expression}, {}, depth,
                        left.application.cost + right.application.cost + commutator_schema->construction_cost, {});
    if (conjugation_schema) for (const auto& transform : snapshot) for (const auto& operation : snapshot)
      if (1 + std::max(transform.application.depth, operation.application.depth) == depth &&
          (policy.mode == GrammarMode::OpenDiscovery ||
           output_type_can_match(ConstructorFamily::Conjugation, transform.application.type, operation.application.type, target)))
        add_application(*conjugation_schema, {transform.application.expression, operation.application.expression}, {}, depth,
                        transform.application.cost + operation.application.cost + conjugation_schema->construction_cost, {});
    result.accounting.peak_frontier = std::max(result.accounting.peak_frontier, states.size());
  }

  if (!budget_ended) {
    result.accounting.relative_complete = true;
    result.accounting.termination_status = "EXHAUSTED_RELATIVE_SPACE";
    result.accounting.termination_reason = "constructor stream exhausted under the recorded grammar/depth/cost scope";
  } else {
    result.accounting.relative_complete = false;
    result.accounting.termination_status = "BUDGET_ENDED";
    result.accounting.termination_reason = "explicit constructor candidate budget ended the run";
  }

  auto quotient_scope = problem.scope.quotient_scope;
  quotient_scope.allowed_construction_kinds.clear();
  quotient_scope.allowed_construction_kinds.push_back("atlas.primitive");
  for (const auto& constructor_schema : result.schemas)
    quotient_scope.allowed_construction_kinds.push_back(constructor_schema.id);
  quotient_scope.grammar_id = "layer21-constructor-grammar-v1";
  quotient_scope.refresh_id();
  result.quotient = search::QuotientSearchEngine{}.run(problem.theory, problem.context, quotient_scope, constructions);
  result.accounting.quotient_merges = result.quotient.metrics.lossless_reductions;
  result.accounting.retained_classes = result.quotient.metrics.retained_classes;
  result.accounting.unresolved += result.quotient.metrics.unresolved_candidates;
  result.accounting.peak_frontier = std::max(result.accounting.peak_frontier, result.quotient.metrics.peak_retained_frontier);
  if (result.quotient.termination == search::TerminationStatus::IncompleteUnknown)
    result.accounting.relative_complete = false;
  for (const auto& equivalence_class : result.quotient.classes) {
    if (!target_type_matches(equivalence_class.type == TypeRef::unknown()
                                 ? TypeCheckResult{TypeCheckStatus::Unknown, TypeRef::unknown(), {}}
                                 : TypeCheckResult{TypeCheckStatus::Valid, equivalence_class.type, {}}, target))
      continue;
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
  if (budget_ended) {
    result.status = "BUDGET_ENDED";
    result.status_reason = result.accounting.termination_reason;
  } else if (result.quotient.termination == search::TerminationStatus::IncompleteUnknown) {
    result.accounting.relative_complete = false;
    result.accounting.termination_status = "INCOMPLETE_UNKNOWN";
    result.accounting.termination_reason = "Layer-16 quotient retained constructor prerequisites as UNKNOWN";
    result.status = result.candidates.empty() ? "INCOMPLETE_UNKNOWN" : "SOLUTION_FOUND_IN_INCOMPLETE_SEARCH";
    result.status_reason = result.accounting.termination_reason;
  } else if (!result.candidates.empty()) {
    result.status = result.candidates.size() > 1 ? "MULTIPLE_STRUCTURAL_SOLUTIONS" : "SOLVED_STRUCTURALLY";
    result.status_reason = "goal-compatible constructor representatives retained after Layer-16 quotient";
  } else {
    result.status = "NO_SOLUTION_IN_RELATIVE_SPACE";
    result.status_reason = "no generated expression of the requested type remained in the recorded constructor language";
  }
  result.accounting.runtime_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  return result;
}

