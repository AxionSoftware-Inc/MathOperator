// Layer 24 search planning and lazy execution engine.
struct SearchScalabilityEngine::Cache {
  std::map<std::string, RichTypeResult> type;
  std::map<std::string, RichStatus> property;
  std::map<std::string, bool> applicability;
  mutable Layer24CacheStats stats;
};

SearchPlan SearchScalabilityEngine::compile_plan(const Layer24Problem& problem, const Layer24Policy& policy) const {
  SearchPlan plan;
  plan.theory_id = problem.theory.semantic_theory.id;
  plan.theory_version = problem.theory.semantic_theory.version;
  plan.theory_digest = semantic::deterministic_id("layer24-theory", problem.theory.canonical());
  plan.context_digest = semantic::deterministic_id("layer24-context", list("identity", {problem.goal.context.id, problem.goal.context.canonical()}));
  plan.regime_digest = semantic::deterministic_id("layer24-regime", list("identity", {problem.goal.regime.id, problem.goal.regime.canonical()}));
  plan.target_type = problem.goal.target_type.canonical();
  plan.required_forms = required_forms(problem.goal);
  plan.required_properties = required_properties(problem.goal);
  plan.required_relations = target_constraints(problem.goal, "space_relation");
  plan.index = build_index(problem.theory);
  plan.limits = policy.limits;
  plan.limits.depth = policy.max_depth;
  plan.limits.cost = policy.max_cost;
  plan.equivalence_theory_id = problem.equivalence_theory_id;

  const auto target_domain = endpoint(problem.goal.target_type, 0);
  const auto target_codomain = endpoint(problem.goal.target_type, 1);
  std::set<std::string> relevant_spaces{target_domain, target_codomain};
  for (const auto& value : problem.goal.constraints) {
    if (value.key == "subspace" || value.key == "relevant_space" || value.key == "tensor_left_domain" ||
        value.key == "tensor_left_codomain" || value.key == "tensor_right_domain" || value.key == "tensor_right_codomain")
      relevant_spaces.insert(value.value);
  }
  relevant_spaces.erase("");
  plan.relevant_spaces.assign(relevant_spaces.begin(), relevant_spaces.end());

  std::set<std::string> relevant_ids;
  auto add_ids = [&](const std::vector<SemanticId>& ids) { relevant_ids.insert(ids.begin(), ids.end()); };
  if (!policy.use_relevance_slice) {
    for (const auto& [id, _] : problem.theory.semantic_theory.operators) relevant_ids.insert(id);
  } else {
    add_ids(plan.index.operators_by_domain[TypeRef::named(target_domain).canonical()]);
    add_ids(plan.index.operators_by_codomain[TypeRef::named(target_codomain).canonical()]);
    for (const auto& space : relevant_spaces) {
      add_ids(plan.index.operators_by_domain[TypeRef::named(space).canonical()]);
      add_ids(plan.index.operators_by_codomain[TypeRef::named(space).canonical()]);
    }
    if (relevant_ids.empty() && !plan.index.operators_by_pair.empty()) {
      // A target with an opaque/structured type still receives a conservative slice.
      for (const auto& [_, ids] : plan.index.operators_by_pair) add_ids(ids);
    }
    // A bounded transitive closure over typed dependencies keeps multi-step paths
    // while avoiding an unconditional full-Theory scan.
    for (std::size_t round = 0; round < policy.max_depth + 1; ++round) {
      std::set<std::string> endpoints;
      for (const auto& id : relevant_ids) {
        const auto* operation = problem.theory.semantic_theory.find_operator(id);
        if (!operation) continue;
        endpoints.insert(operation->domain.canonical());
        endpoints.insert(operation->codomain.canonical());
      }
      std::set<std::string> additions;
      for (const auto& [id, operation] : problem.theory.semantic_theory.operators) {
        if (endpoints.count(operation.domain.canonical()) || endpoints.count(operation.codomain.canonical())) additions.insert(id);
      }
      const auto old_size = relevant_ids.size();
      relevant_ids.insert(additions.begin(), additions.end());
      if (relevant_ids.size() == old_size) break;
    }
    // Endpoint-neighbour closure alone misses chains whose intermediate spaces
    // are not target endpoints.  Compile bounded forward and backward demand
    // distances so every operator on a typed path to the goal is indexed.
    std::map<std::string, std::size_t> forward{{target_domain, 0}};
    std::map<std::string, std::size_t> backward{{target_codomain, 0}};
    for (std::size_t step = 0; step < policy.max_depth; ++step) {
      const auto previous = forward;
      for (const auto& [_, operation] : problem.theory.semantic_theory.operators) {
        const auto from = decode_type_name(operation.domain.canonical());
        const auto to = decode_type_name(operation.codomain.canonical());
        const auto found = previous.find(from);
        if (found != previous.end() && found->second + 1 <= policy.max_depth)
          forward[to] = std::min(forward.count(to) ? forward[to] : policy.max_depth + 1, found->second + 1);
      }
    }
    for (std::size_t step = 0; step < policy.max_depth; ++step) {
      const auto previous = backward;
      for (const auto& [_, operation] : problem.theory.semantic_theory.operators) {
        const auto from = decode_type_name(operation.domain.canonical());
        const auto to = decode_type_name(operation.codomain.canonical());
        const auto found = previous.find(to);
        if (found != previous.end() && found->second + 1 <= policy.max_depth)
          backward[from] = std::min(backward.count(from) ? backward[from] : policy.max_depth + 1, found->second + 1);
      }
    }
    for (const auto& [id, operation] : problem.theory.semantic_theory.operators) {
      const auto from = decode_type_name(operation.domain.canonical());
      const auto to = decode_type_name(operation.codomain.canonical());
      const auto f = forward.find(from);
      const auto b = backward.find(to);
      if (f != forward.end() && b != backward.end() && f->second + 1 + b->second <= policy.max_depth) relevant_ids.insert(id);
    }
  }
  plan.relevant_operators.assign(relevant_ids.begin(), relevant_ids.end());
  for (const auto& id : plan.relevant_operators) {
    for (const auto& fact : problem.theory.operator_properties) if (fact.operator_id == id && is_trusted(fact.fact_kind)) plan.relevant_facts.push_back(fact.id);
  }
  for (const auto& relation : problem.theory.space_relations) {
    if ((relevant_spaces.count(relation.left) || relevant_spaces.count(relation.right)) && is_trusted(relation.fact_kind)) plan.relevant_facts.push_back(relation.id);
  }
  sort_unique_ids(plan.relevant_facts);

  auto schemas = schemas_or_default(problem);
  plan.schemas_considered.clear();
  for (auto schema : schemas) {
    schema.refresh_id();
    const bool output_ok = !policy.use_output_demand || schema_form_satisfied(problem.goal, schema);
    const bool property_ok = !policy.use_property_demand || std::all_of(plan.required_properties.begin(), plan.required_properties.end(),
                                                                          [&](const auto& property) { return schema_can_produce_property(schema, property); });
    if (output_ok && property_ok) plan.schemas_considered.push_back(std::move(schema));
    else plan.schemas_avoided.push_back(schema.id);
  }
  plan.schemas_considered.erase(std::remove_if(plan.schemas_considered.begin(), plan.schemas_considered.end(),
                                                [&](const auto& schema) { return schema.id == ""; }), plan.schemas_considered.end());
  plan.backward_demands.push_back("type=" + plan.target_type);
  for (const auto& form : plan.required_forms) plan.backward_demands.push_back("form=" + form);
  for (const auto& property : plan.required_properties) plan.backward_demands.push_back("property=" + property);
  for (const auto& relation : plan.required_relations) plan.backward_demands.push_back("relation=" + relation);
  for (const auto& schema : schemas) if (!schema_form_satisfied(problem.goal, schema)) plan.impossible_families.push_back(family_name(schema.family));
  sort_unique(plan.impossible_families);
  plan.digest = semantic::deterministic_id("layer24-search-plan", plan.canonical());
  return plan;
}

Layer24CacheStats SearchScalabilityEngine::cache_stats() const {
  if (!cache_) return {};
  return cache_->stats;
}

void SearchScalabilityEngine::clear_cache() const {
  if (!cache_) cache_ = std::make_shared<Cache>();
  ++cache_->stats.invalidation_events;
  cache_->type.clear();
  cache_->property.clear();
  cache_->applicability.clear();
}

Layer24Result SearchScalabilityEngine::run(const Layer24Problem& problem, const Layer24Policy& policy, const SearchMode mode) const {
  if (!cache_) cache_ = std::make_shared<Cache>();
  const auto planning_start = Clock::now();
  Layer24Result result;
  result.problem = problem;
  result.policy = policy;
  result.mode = mode;
  result.plan = compile_plan(problem, policy);
  result.metrics.full_theory_operators = problem.theory.semantic_theory.operators.size();
  result.metrics.slice_operators = result.plan.relevant_operators.size();
  result.metrics.full_theory_facts = problem.theory.semantic_theory.facts.size() + problem.theory.operator_properties.size() + problem.theory.space_relations.size();
  result.metrics.slice_facts = result.plan.relevant_facts.size();
  result.metrics.schema_families_total = schemas_or_default(problem).size();
  result.metrics.schema_families_considered = result.plan.schemas_considered.size();
  result.metrics.schema_skipped_by_output_demand = result.plan.schemas_avoided.size();
  result.metrics.operands_total = result.metrics.full_theory_operators;
  result.metrics.planning_ms = std::chrono::duration<double, std::milli>(Clock::now() - planning_start).count();
  result.metrics.index_build_ms = result.metrics.planning_ms;

  const auto target_domain = endpoint(problem.goal.target_type, 0);
  const auto target_codomain = endpoint(problem.goal.target_type, 1);
  const auto target_forms = required_forms(problem.goal);
  const auto properties = required_properties(problem.goal);
  const bool reference = mode == SearchMode::ReferenceExhaustive;
  const auto theory_digest = result.plan.theory_digest;
  const auto all_schemas = schemas_or_default(problem);
  const auto& schemas = reference ? all_schemas : result.plan.schemas_considered;
  std::set<std::string> slice_ids(result.plan.relevant_operators.begin(), result.plan.relevant_operators.end());
  std::map<std::string, RichExpressionPtr> expression_memo;
  std::map<std::string, std::size_t> canonical_class_index;
  std::vector<Node> all_nodes;
  std::vector<Node> frontier;

  std::function<RichTypeResult(const RichExpressionPtr&)> cached_type;
  cached_type = [&](const RichExpressionPtr& expression) -> RichTypeResult {
    const auto key = cache_type_key(theory_digest, problem.goal.context, problem.goal.regime, expression);
    const auto found = cache_->type.find(key);
    if (found != cache_->type.end()) {
      ++cache_->stats.type_hits;
      ++result.metrics.cache_type_hits;
      return found->second;
    }
    ++cache_->stats.type_misses;
    ++result.metrics.cache_type_misses;
    auto value = rich::type_check(expression, problem.theory);
    // Indexed family membership is tracked separately from concrete index
    // instantiation.  If a declaration already has concrete endpoints, the
    // Layer-24 family index may use that endpoint type soundly; adjacency is
    // still checked independently before construction.
    if (expression && expression->kind == rich::RichExpression::Kind::OperatorReference &&
        value.status == RichStatus::Unknown) {
      const auto* declaration = problem.theory.semantic_theory.find_operator(expression->reference_id);
      if (declaration && declaration->indexed() && declaration->domain.arguments.empty() && declaration->codomain.arguments.empty())
        value = {RichStatus::Satisfied, TypeRef::operator_type(declaration->domain, declaration->codomain), {}};
    }
    if (expression && expression->kind == rich::RichExpression::Kind::Composition && expression->children.size() == 2) {
      const auto outer = cached_type(expression->children[0]);
      const auto inner = cached_type(expression->children[1]);
      if (outer.status == RichStatus::Satisfied && inner.status == RichStatus::Satisfied) {
        value = endpoint(outer.type, 0) == endpoint(inner.type, 1)
                    ? RichTypeResult{RichStatus::Satisfied, TypeRef::operator_type(TypeRef::named(endpoint(inner.type, 0)), TypeRef::named(endpoint(outer.type, 1))), {}}
                    : RichTypeResult{RichStatus::Violated, TypeRef::unknown(), "composition spaces do not match"};
      }
    }
    if (expression && expression->kind == rich::RichExpression::Kind::Product && expression->children.size() == 2 &&
        (expression->reference_id == "commutator" || expression->reference_id == "conjugation")) {
      const auto left = cached_type(expression->children[0]);
      const auto right = cached_type(expression->children[1]);
      if (left.status == RichStatus::Satisfied && right.status == RichStatus::Satisfied) {
        const auto left_domain = endpoint(left.type, 0);
        const auto left_codomain = endpoint(left.type, 1);
        const auto right_domain = endpoint(right.type, 0);
        const auto right_codomain = endpoint(right.type, 1);
        if (expression->reference_id == "commutator" && left_domain == left_codomain && right_domain == right_codomain &&
            left_domain == right_domain)
          value = {RichStatus::Satisfied, operator_type(left_domain, left_codomain), {}};
        else if (expression->reference_id == "conjugation" && right_domain == right_codomain && left_codomain == right_domain)
          value = {RichStatus::Satisfied, operator_type(left_domain, left_domain), {}};
        else
          value = {RichStatus::Violated, TypeRef::unknown(), "special product form has incompatible operator endpoints"};
      } else if (left.status == RichStatus::Violated || right.status == RichStatus::Violated)
        value = {RichStatus::Violated, TypeRef::unknown(), "special product child type is invalid"};
      else
        value = {RichStatus::Unknown, TypeRef::unknown(), "special product child type is unresolved"};
    }
    cache_->type.emplace(key, value);
    return value;
  };

  auto cached_property = [&](const RichExpressionPtr& expression, const std::string& property) -> RichStatus {
    const auto key = cache_property_key(theory_digest, problem.goal.context, problem.goal.regime, expression, property);
    const auto found = cache_->property.find(key);
    if (found != cache_->property.end()) {
      ++cache_->stats.property_hits;
      ++result.metrics.cache_property_hits;
      return found->second;
    }
    ++cache_->stats.property_misses;
    ++result.metrics.cache_property_misses;
    rich::RichConstraint requirement;
    requirement.key = property;
    const auto value = rich::RichSemanticEngine{}.entail_property(problem.theory, expression, requirement);
    cache_->property.emplace(key, value);
    return value;
  };

  auto intern = [&](RichExpressionPtr expression) -> RichExpressionPtr {
    if (!expression) return nullptr;
    const auto key = expression_key(expression);
    const auto found = expression_memo.find(key);
    if (found != expression_memo.end()) {
      ++result.metrics.expression_memo_hits;
      return found->second;
    }
    expression_memo.emplace(key, expression);
    ++result.metrics.materialized_expressions;
    return expression;
  };

  auto make_primitive_node = [&](const SemanticId& id) -> std::optional<Node> {
    if (!problem.theory.semantic_theory.find_operator(id)) return std::nullopt;
    auto expression = intern(rich::RichExpression::operator_reference(id));
    if (!expression) return std::nullopt;
    return Node{expression, cached_type(expression), 0, 1};
  };

  std::vector<SemanticId> primitive_ids;
  for (const auto& [id, _] : problem.theory.semantic_theory.operators)
    if (reference || !policy.use_relevance_slice || slice_ids.count(id)) primitive_ids.push_back(id);
  std::sort(primitive_ids.begin(), primitive_ids.end());

  auto schema_is_enabled = [&](const Layer24Schema& schema) {
    if (!schema.usable_in_reference && reference) return false;
    if (!schema.usable_in_optimized && !reference) return false;
    return true;
  };

  auto type_for = [&](const Node& node) { return node.type; };

  auto append_candidate = [&](const Layer24Schema& schema, const RichExpressionPtr& expression,
                              const std::vector<Node>& children, std::size_t depth, std::size_t cost) {
    if (!expression) return;
    Layer24Candidate candidate;
    candidate.schema_id = schema.id;
    candidate.family = family_name(schema.family);
    candidate.expression = intern(expression);
    candidate.type = cached_type(candidate.expression);
    candidate.depth = depth;
    candidate.cost = cost;
    candidate.form_satisfied = required_form_satisfied(problem.goal, candidate.expression);
    candidate.property_status = RichStatus::Satisfied;
    auto property_for_candidate = [&](const std::string& property) {
      if (candidate.expression && candidate.expression->kind == rich::RichExpression::Kind::Product &&
          candidate.expression->reference_id == "conjugation" && candidate.expression->children.size() == 2 &&
          property == "invertible")
        return cached_property(candidate.expression->children.front(), property);
      return cached_property(candidate.expression, property);
    };
    for (const auto& property : properties) {
      const auto status = property_for_candidate(property);
      if (status == RichStatus::Violated || status == RichStatus::Unsupported) candidate.property_status = status;
      else if (status == RichStatus::Unknown && candidate.property_status == RichStatus::Satisfied) candidate.property_status = RichStatus::Unknown;
      if (status == RichStatus::Unknown) {
        rich::RichProofObligation obligation;
        obligation.predicate = property + "(" + expression_key(candidate.expression) + ")";
        obligation.reason = "property demand remains UNKNOWN; no negative inference";
        obligation.status = rich::RichStatus::Unknown;
        obligation.refresh_id();
        candidate.obligations.push_back(std::move(obligation));
      }
    }
    candidate.unknown = candidate.type.status == RichStatus::Unknown || candidate.property_status == RichStatus::Unknown;
    const bool exact = type_equal(candidate.type, problem.goal.target_type) && candidate.form_satisfied &&
                       candidate.property_status == RichStatus::Satisfied;
    bool output_relevant = true;
    const auto output_form = form_for_schema(schema);
    if (schema.arity == 1 && !children.empty() && children.front().type.status == RichStatus::Satisfied && output_form == "restriction")
      output_relevant = endpoint(children.front().type.type, 1) == target_codomain;
    if (schema.arity == 2 && children.size() == 2 && children[0].type.status == RichStatus::Satisfied &&
        children[1].type.status == RichStatus::Satisfied) {
      if (output_form == "composition" || output_form == "indexed_composition")
        output_relevant = endpoint(children[0].type.type, 1) == target_codomain && endpoint(children[1].type.type, 0) == target_domain;
      else if (output_form == "commutator" || output_form == "conjugation") {
        std::string target_space;
        output_relevant = target_endomorphism(problem.goal.target_type, &target_space) &&
                          node_endpoint_matches(children[0].type, target_space, target_space) &&
                          node_endpoint_matches(children[1].type, target_space, target_space);
      }
    }
    const bool open_goal = output_relevant && candidate.form_satisfied && candidate.type.status != RichStatus::Violated &&
                           candidate.property_status != RichStatus::Violated &&
                           (!target_forms.empty() || !properties.empty());
    candidate.retained = exact || (candidate.unknown && policy.retain_unknown && open_goal);
    const bool defer_this_unknown = candidate.unknown &&
                                   (policy.defer_unknown ||
                                    (policy.limits.unknown_states != 0 && result.metrics.unknown_states >= policy.limits.unknown_states));
    if (defer_this_unknown) {
      candidate.retained = false;
      result.termination = Layer24Termination::IncompleteUnknown;
    }
    candidate.refresh_id();
    const auto key = candidate_key(candidate, problem);
    const auto found = canonical_class_index.find(key);
    if (found != canonical_class_index.end()) {
      ++result.metrics.canonical_duplicate_merges;
      result.ledger.record(candidate.id, "CANONICAL_DUPLICATE", "same semantic expression/type/context canonical key");
      result.candidates[found->second].provenance_paths += 1;
      return;
    }
    canonical_class_index.emplace(key, result.candidates.size());
    result.metrics.proof_obligations += candidate.obligations.size();
    result.metrics.open_obligations += candidate.obligations.size();
    if (candidate.type.status == RichStatus::Violated) {
      ++result.metrics.type_invalid;
      result.ledger.record(candidate.id, "PRUNED_TYPE", candidate.type.reason);
    } else if (candidate.unknown) {
      ++result.metrics.unknown_states;
      if (defer_this_unknown) {
        ++result.metrics.unknown_deferred;
        result.ledger.record(candidate.id, "UNKNOWN_DEFERRED", "UNKNOWN budget/policy deferred this goal-relevant branch");
      } else if (candidate.retained) {
        ++result.metrics.unknown_retained;
        result.unknown_ids.push_back(candidate.id);
        result.ledger.record(candidate.id, "UNKNOWN_RETAINED", "goal-relevant UNKNOWN retained with proof obligation");
      }
    } else if (candidate.retained) {
      ++result.metrics.exact_valid_states;
      ++result.metrics.retained_exact;
      result.retained_ids.push_back(candidate.id);
      result.ledger.record(candidate.id, "STATE_RETAINED", "exact typed/property/form match");
    } else {
      ++result.metrics.property_pruned;
      result.ledger.record(candidate.id, "PRUNED_PROPERTY", "candidate does not satisfy the declared goal form/property");
    }
    result.candidates.push_back(std::move(candidate));
  };

  auto schema_candidates = [&](const Layer24Schema& schema, const std::vector<Node>& pool, std::size_t depth) {
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    if (schema.arity == 1) {
      for (std::size_t i = 0; i < pool.size(); ++i) {
        const auto type = type_for(pool[i]);
        bool keep = true;
        if (!reference && policy.use_output_demand) {
          const auto form = form_for_schema(schema);
          if (form == "restriction") keep = node_endpoint_matches(type, "", target_codomain) || endpoint(type.type, 1) == target_codomain;
          else if (form == "adjoint" || form == "dual_map") keep = endpoint(type.type, 0) == target_codomain && endpoint(type.type, 1) == target_domain;
          else if (form == "primitive") keep = type_equal(type, problem.goal.target_type);
        }
        if (keep) pairs.emplace_back(i, 0);
        else { ++result.metrics.operands_avoided_by_type_index; result.ledger.record("", "OPERAND_SKIPPED_BY_TYPE_INDEX", "unary output-demand index"); }
      }
    } else {
      std::vector<std::size_t> left_indices, right_indices;
      for (std::size_t i = 0; i < pool.size(); ++i) {
        const auto type = type_for(pool[i]);
        bool left_keep = true;
        bool right_keep = true;
        if (!reference && policy.use_output_demand) {
          const auto form = form_for_schema(schema);
          if (form == "commutator" || form == "conjugation") {
            std::string target_space;
            target_endomorphism(problem.goal.target_type, &target_space);
            left_keep = right_keep = node_endpoint_matches(type, target_space, target_space);
          } else if (form == "composition" || form == "indexed_composition") {
            // At depth one these are final-output operands.  At a deeper
            // frontier, an operand may be an internal prefix/suffix whose
            // endpoint is not the goal endpoint yet; pruning it here would
            // break finite-grammar completeness for multi-step paths.
            if (policy.max_depth == 1 && depth == 1) {
              left_keep = endpoint(type.type, 1) == target_codomain;
              right_keep = endpoint(type.type, 0) == target_domain;
            }
          } else if (form == "tensor") {
            const auto required_domain = target_constraint(problem.goal, "tensor_left_domain");
            const auto required_right_domain = target_constraint(problem.goal, "tensor_right_domain");
            const auto required_codomain = target_constraint(problem.goal, "tensor_left_codomain");
            const auto required_right_codomain = target_constraint(problem.goal, "tensor_right_codomain");
            if (!required_domain.empty()) left_keep = endpoint(type.type, 0) == required_domain && endpoint(type.type, 1) == required_codomain;
            if (!required_right_domain.empty()) right_keep = endpoint(type.type, 0) == required_right_domain && endpoint(type.type, 1) == required_right_codomain;
          }
        }
        if (left_keep) left_indices.push_back(i); else ++result.metrics.operands_avoided_by_type_index;
        if (right_keep) right_indices.push_back(i); else ++result.metrics.operands_avoided_by_type_index;
      }
      for (const auto i : left_indices) for (const auto j : right_indices) pairs.emplace_back(i, j);
      const std::size_t potential = pool.size() * pool.size();
      const std::size_t selected = left_indices.size() * right_indices.size();
      if (!reference && potential > selected) result.metrics.operands_avoided_by_type_index += potential - selected;
    }
    return pairs;
  };

  auto process_schema = [&](const Layer24Schema& schema, const std::vector<Node>& pool, std::size_t depth) {
    if (!schema_is_enabled(schema)) return;
    const auto pairs = schema_candidates(schema, pool, depth);
    const auto potential = schema.arity == 1 ? pool.size() : pool.size() * pool.size();
    result.metrics.raw_schema_attempts += reference ? potential : pairs.size();
    if (reference) result.metrics.baseline_attempted += potential;
    else result.metrics.optimized_attempted += pairs.size();
    for (const auto& [i, j] : pairs) {
      if (policy.limits.raw_schema_attempts != 0 && result.metrics.raw_schema_attempts > policy.limits.raw_schema_attempts) {
        ++result.metrics.resource_pruned;
        result.ledger.record("", "RESOURCE_PRUNED", "raw schema-attempt budget");
        result.termination = Layer24Termination::BudgetEnded;
        result.metrics.termination_status = to_string(result.termination);
        result.metrics.termination_reason = "raw_schema_attempts budget";
        return;
      }
      std::vector<Node> children;
      if (schema.arity == 1) children.push_back(pool[i]);
      else children = {pool[i], pool[j]};
      if (schema.id == "layer24.indexed-composition" && !pair_is_index_adjacent(problem.theory, children[0].expression, children[1].expression)) {
        ++result.metrics.index_pruned;
        result.ledger.record("", "PRUNED_INDEX", "indexed family offset is not adjacent");
        continue;
      }
      const auto left_type = schema.arity == 2 ? type_for(children[0]) : RichTypeResult{};
      const auto right_type = schema.arity == 2 ? type_for(children[1]) : RichTypeResult{};
      const auto form = form_for_schema(schema);
      if (schema.arity == 2 && (form == "commutator" || form == "conjugation" || form == "composition" || form == "indexed_composition")) {
        bool type_possible = left_type.status == RichStatus::Satisfied && right_type.status == RichStatus::Satisfied;
        if (type_possible && (form == "commutator" || form == "conjugation")) {
          const auto ld = endpoint(left_type.type, 0), lc = endpoint(left_type.type, 1);
          const auto rd = endpoint(right_type.type, 0), rc = endpoint(right_type.type, 1);
          type_possible = form == "commutator" ? (ld == lc && rd == rc && ld == rd) : (rd == rc && lc == rd);
        }
        if (type_possible && (form == "composition" || form == "indexed_composition"))
          type_possible = endpoint(left_type.type, 0) == endpoint(right_type.type, 1);
        if (!type_possible) {
          ++result.metrics.type_invalid;
          result.ledger.record("", "PRUNED_TYPE", "typed child signature rejects constructor before expression allocation");
          continue;
        }
      }
      if (schema.id == "layer24.primitive") {
        append_candidate(schema, children.front().expression, children, depth, children.front().cost);
        continue;
      }
      std::vector<std::string> child_keys;
      for (const auto& child : children) child_keys.push_back(node_type_key(child, problem.theory, problem.goal.context, problem.goal.regime));
      const auto app_key = cache_applicability_key(theory_digest, schema, problem.goal, child_keys);
      auto app = cache_->applicability.find(app_key);
      bool applicable = false;
      if (app != cache_->applicability.end()) {
        ++cache_->stats.applicability_hits;
        applicable = app->second;
      } else {
        ++cache_->stats.applicability_misses;
        const auto form = form_for_schema(schema);
        applicable = form != "restriction" || !target_constraint(problem.goal, "subspace").empty();
        cache_->applicability.emplace(app_key, applicable);
      }
      if (!applicable) {
        ++result.metrics.unknown_states;
        result.ledger.record("", "UNKNOWN_RETAINED", "constructor side condition is unresolved");
        continue;
      }
      std::vector<RichExpressionPtr> expression_children{children[0].expression};
      if (schema.arity == 2) expression_children.push_back(children[1].expression);
      const auto expression = make_expression(schema, expression_children, problem.goal);
      if (!expression) {
        ++result.metrics.type_invalid;
        result.ledger.record("", "PRUNED_TYPE", "constructor expression could not be materialized");
        continue;
      }
      append_candidate(schema, expression, children, depth, children[0].cost + (schema.arity == 2 ? children[1].cost : 0) + schema.construction_cost);
    }
  };

  const auto search_start = Clock::now();
  // Primitive references are compact operands. Reference mode also materializes
  // primitive candidates; optimized mode keeps them lazy unless a schema needs
  // them or the primitive itself is the requested output form.
  if (reference || has_value(target_forms, "primitive")) {
    for (const auto& id : primitive_ids) {
      const auto node = make_primitive_node(id);
      if (node) {
        append_candidate(all_schemas.front(), node->expression, {*node}, 0, 1);
        all_nodes.push_back(*node);
      }
    }
  } else {
    for (const auto& id : primitive_ids) {
      const auto node = make_primitive_node(id);
      if (node) all_nodes.push_back(*node);
    }
  }
  frontier = all_nodes;
  result.metrics.peak_frontier = std::max(result.metrics.peak_frontier, frontier.size());

  for (std::size_t depth = 1; depth <= policy.max_depth && result.termination != Layer24Termination::BudgetEnded; ++depth) {
    std::vector<Node> eligible;
    for (const auto& node : all_nodes) if (node.depth < depth && node.depth + depth <= policy.max_depth + 1) eligible.push_back(node);
    if (eligible.empty()) eligible = all_nodes;
    for (const auto& schema : schemas) {
      if (!family_goal_match(schema, problem.goal) && !reference) {
        if (has_value(target_forms, "constructor_form")) {
          ++result.metrics.schema_skipped_by_output_demand;
          result.ledger.record(schema.id, "SCHEMA_SKIPPED_BY_OUTPUT_DEMAND", "schema family cannot produce requested constructor form");
        }
        continue;
      }
      if (!schema_has_form(schema, target_forms) && !reference) {
        ++result.metrics.schema_skipped_by_output_demand;
        result.ledger.record(schema.id, "SCHEMA_SKIPPED_BY_OUTPUT_DEMAND", "schema output contract cannot satisfy target form");
        continue;
      }
      bool property_ok = true;
      for (const auto& property : properties) if (!schema_can_produce_property(schema, property)) property_ok = false;
      if (!property_ok && !reference) {
        ++result.metrics.schema_skipped_by_property_demand;
        result.ledger.record(schema.id, "SCHEMA_SKIPPED_BY_PROPERTY_DEMAND", "schema has no trusted property conclusion for demand");
        continue;
      }
      process_schema(schema, eligible, depth);
    }
    frontier.clear();
    // Newly materialized exact/open candidates become the next compact frontier.
    for (const auto& candidate : result.candidates) {
      if (candidate.depth == depth && candidate.expression && candidate.type.status != RichStatus::Violated)
        frontier.push_back({candidate.expression, candidate.type, candidate.depth, candidate.cost});
    }
    all_nodes.insert(all_nodes.end(), frontier.begin(), frontier.end());
    if (policy.limits.frontier_size != 0 && frontier.size() > policy.limits.frontier_size) {
      result.metrics.resource_pruned += frontier.size() - policy.limits.frontier_size;
      result.ledger.record("", "RESOURCE_PRUNED", "frontier-size budget");
      result.termination = Layer24Termination::BudgetEnded;
      result.metrics.termination_status = to_string(result.termination);
      result.metrics.termination_reason = "frontier_size budget";
      break;
    }
    result.metrics.peak_frontier = std::max(result.metrics.peak_frontier, frontier.size());
  }

  result.metrics.naive_potential_meetings = result.candidates.size() * std::max<std::size_t>(1, target_forms.size() + properties.size());
  const std::size_t indexed_candidates = result.retained_ids.size() + result.unknown_ids.size();
  result.metrics.frontier_meeting_attempts = indexed_candidates;
  result.metrics.frontier_meeting_successes = result.metrics.retained_exact;
  for (std::size_t i = 0; i < result.metrics.frontier_meeting_attempts; ++i)
    result.ledger.record("", "FRONTIER_MEETING_ATTEMPT", "indexed demand signature match");
  for (std::size_t i = 0; i < result.metrics.frontier_meeting_successes; ++i)
    result.ledger.record("", "FRONTIER_MEETING_SUCCESS", "exact typed candidate met the indexed demand");
  result.metrics.search_ms = std::chrono::duration<double, std::milli>(Clock::now() - search_start).count();
  if (result.termination != Layer24Termination::BudgetEnded) {
    if (result.metrics.unknown_deferred != 0) result.termination = Layer24Termination::IncompleteUnknown;
    else result.termination = Layer24Termination::ExhaustedRelativeSpace;
    result.metrics.termination_status = to_string(result.termination);
    result.metrics.termination_reason = result.metrics.unknown_states == 0 ? "all declared constructions processed" : "all UNKNOWN branches processed and retained explicitly";
  }
  result.metrics.relative_complete = result.termination == Layer24Termination::ExhaustedRelativeSpace;
  result.metrics.retained_unknown = result.metrics.unknown_retained;
  result.status_reason = result.metrics.unknown_retained == 0 ? "exact structural candidates retained" : "UNKNOWN candidates retained with open obligations";
  result.ledger.record("", "STATE_RETAINED", "final canonical frontier accounting");
  result.ledger.record_digest = semantic::deterministic_id("layer24-ledger", result.ledger.canonical());
  return result;
}

