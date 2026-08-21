const char* to_string(MatchStatus value) {
  switch (value) {
    case MatchStatus::Match: return "MATCH";
    case MatchStatus::NoMatch: return "NO_MATCH";
    case MatchStatus::Unknown: return "UNKNOWN";
  }
  return "UNKNOWN";
}

const char* to_string(ConstraintStatus value) {
  switch (value) {
    case ConstraintStatus::Satisfied: return "SATISFIED";
    case ConstraintStatus::Violated: return "VIOLATED";
    case ConstraintStatus::Unknown: return "UNKNOWN";
  }
  return "UNKNOWN";
}

const char* to_string(RuleDirection value) {
  switch (value) {
    case RuleDirection::Forward: return "FORWARD";
    case RuleDirection::Backward: return "BACKWARD";
    case RuleDirection::Both: return "BOTH";
  }
  return "BACKWARD";
}

const char* to_string(RuleSoundness value) {
  switch (value) {
    case RuleSoundness::EquivalencePreserving: return "EQUIVALENCE_PRESERVING";
    case RuleSoundness::SufficientPrecondition: return "SUFFICIENT_PRECONDITION";
    case RuleSoundness::Heuristic: return "HEURISTIC";
  }
  return "HEURISTIC";
}

const char* to_string(GoalStatus value) {
  switch (value) {
    case GoalStatus::Open: return "OPEN";
    case GoalStatus::Satisfied: return "SATISFIED";
    case GoalStatus::Decomposed: return "DECOMPOSED";
    case GoalStatus::BlockedUnknown: return "BLOCKED_UNKNOWN";
    case GoalStatus::Unsupported: return "UNSUPPORTED";
    case GoalStatus::Contradicted: return "CONTRADICTED";
    case GoalStatus::BudgetEnded: return "BUDGET_ENDED";
  }
  return "OPEN";
}

const char* to_string(GoalSearchStatus value) {
  switch (value) {
    case GoalSearchStatus::SolvedStructurally: return "SOLVED_STRUCTURALLY";
    case GoalSearchStatus::MultipleStructuralSolutions: return "MULTIPLE_STRUCTURAL_SOLUTIONS";
    case GoalSearchStatus::NoSolutionInRelativeSpace: return "NO_SOLUTION_IN_RELATIVE_SPACE";
    case GoalSearchStatus::BudgetEnded: return "BUDGET_ENDED";
    case GoalSearchStatus::IncompleteUnknown: return "INCOMPLETE_UNKNOWN";
    case GoalSearchStatus::UnderSpecified: return "UNDER_SPECIFIED";
    case GoalSearchStatus::InvalidProblem: return "INVALID_PROBLEM";
    case GoalSearchStatus::Failed: return "FAILED";
  }
  return "FAILED";
}

const char* to_string(GoalLedgerReason value) {
  switch (value) {
    case GoalLedgerReason::ForwardFactGenerated: return "FORWARD_FACT_GENERATED";
    case GoalLedgerReason::ForwardConstructionGenerated: return "FORWARD_CONSTRUCTION_GENERATED";
    case GoalLedgerReason::ForwardTypeInvalid: return "FORWARD_TYPE_INVALID";
    case GoalLedgerReason::ForwardTypeUnknown: return "FORWARD_TYPE_UNKNOWN";
    case GoalLedgerReason::BackwardGoalGenerated: return "BACKWARD_GOAL_GENERATED";
    case GoalLedgerReason::TypeInvalid: return "TYPE_INVALID";
    case GoalLedgerReason::RegimeInvalid: return "REGIME_INVALID";
    case GoalLedgerReason::ConstraintUnknown: return "CONSTRAINT_UNKNOWN";
    case GoalLedgerReason::QuotientMerge: return "QUOTIENT_MERGE";
    case GoalLedgerReason::FrontierMeetingAttempted: return "FRONTIER_MEETING_ATTEMPTED";
    case GoalLedgerReason::SuccessfulMeeting: return "SUCCESSFUL_MEETING";
    case GoalLedgerReason::RejectedMeeting: return "REJECTED_MEETING";
    case GoalLedgerReason::GoalDecomposition: return "GOAL_DECOMPOSITION";
    case GoalLedgerReason::BudgetPruned: return "BUDGET_PRUNED";
    case GoalLedgerReason::UnresolvedGoal: return "UNRESOLVED_GOAL";
    case GoalLedgerReason::UnsupportedRule: return "UNSUPPORTED_RULE";
    case GoalLedgerReason::NoMatch: return "NO_MATCH";
  }
  return "NO_MATCH";
}

std::string Substitution::canonical() const {
  std::vector<std::string> values;
  for (const auto& [name, expression] : expressions) values.push_back(list("expression_binding", {name, expression_canonical(expression)}));
  for (const auto& [name, index] : indices) values.push_back(list("index_binding", {name, index.canonical()}));
  for (const auto& [name, value] : parameters) values.push_back(list("parameter_binding", {name, value}));
  return list("substitution", values, false);
}

std::string MatchResult::canonical() const { return list("match", {to_string(status), substitution.canonical(), reason}); }
std::string ConstraintState::canonical() const { return list("constraint_state", {constraint.canonical(), to_string(status), reason}); }

void GoalSearchScope::refresh_id() { quotient_scope.refresh_id(); }
std::string GoalSearchScope::canonical() const {
  return list("goal_scope", {quotient_scope.canonical(), forward_grammar_id, backward_rule_set_id,
                              std::to_string(max_forward_depth), std::to_string(max_backward_depth),
                              std::to_string(max_total_steps), std::to_string(candidate_budget),
                              std::to_string(deterministic_seed)});
}
bool GoalSearchScope::valid(std::string* reason) const {
  if (!quotient_scope.valid(reason)) return false;
  if (forward_grammar_id.empty() || backward_rule_set_id.empty()) {
    if (reason) *reason = "forward/backward grammar identity is missing";
    return false;
  }
  return true;
}
std::string SearchPolicy::canonical() const {
  return list("search_policy", {exhaustive ? "exhaustive" : "bounded", stop_after_first ? "first" : "all",
                                 std::to_string(max_solutions)});
}

void GoalRule::refresh_id() { id = semantic::deterministic_id("goal_rule", canonical()); }
std::string GoalRule::canonical() const {
  return list("goal_rule", {name, to_string(direction), to_string(soundness), pattern_context.canonical(),
                             conclusion.canonical(), list("premises", canonical_values(premises, [](const auto& item) { return item.canonical(); })),
                             list("conditions", canonical_values(conditions, [](const auto& item) { return item.canonical(); })),
                             regime.canonical(), provenance.canonical()});
}
bool GoalRule::backward_safe() const {
  return (direction == RuleDirection::Backward || direction == RuleDirection::Both) &&
         soundness != RuleSoundness::Heuristic && !id.empty() && !premises.empty();
}

void Problem::refresh_id() { theory.refresh_id(); scope.refresh_id(); }
std::string Problem::canonical() const {
  return list("problem", {theory.id, context.canonical(), target.canonical(), scope.canonical(), policy.canonical(),
                           list("rules", canonical_values(rules, [](const auto& item) { return item.canonical(); })),
                           list("seeds", canonical_values(forward_seed_constructions,
                                                            [](const auto& item) { return item.canonical(); }))});
}
bool Problem::valid(std::string* reason) const {
  if (theory.id.empty() || theory.version.empty()) { if (reason) *reason = "problem theory identity/version is missing"; return false; }
  if (context.id.empty()) { if (reason) *reason = "problem context identity is missing"; return false; }
  if (!scope.valid(reason)) return false;
  if (target.operands.empty()) { if (reason) *reason = "problem target is empty"; return false; }
  return true;
}

void GoalState::refresh_id() {
  id = semantic::deterministic_id("goal_state", list("goal_identity", {target.canonical(), context.id, std::to_string(depth),
                                                                         parent_goal_id, rule_used}));
}
std::string GoalState::canonical() const {
  return list("goal_state", {id, target.canonical(), context.canonical(), to_string(status), std::to_string(depth),
                              parent_goal_id, rule_used,
                              list("children", generated_subgoals, false),
                              list("constraints", canonical_values(constraints, [](const auto& item) { return item.canonical(); })),
                              provenance.canonical(), reason});
}

void ForwardState::refresh_id() { id = semantic::deterministic_id("forward_state", list("forward_identity", {judgment.canonical(), std::to_string(depth)})); }
std::string ForwardState::canonical() const {
  return list("forward_state", {id, judgment.canonical(), construction ? construction->canonical() : "none",
                                 list("lineage", lineage, false), std::to_string(depth), reason});
}

void MeetRecord::refresh_id() { id = semantic::deterministic_id("meet", list("meet_identity", {goal_id, forward_state_id, match.canonical()})); }
std::string MeetRecord::canonical() const {
  return list("meet", {id, goal_id, forward_state_id, match.canonical(), context_id, regime_id, reason});
}

void SolutionCandidate::refresh_id() {
  id = semantic::deterministic_id("solution_candidate", list("solution_identity", {target.canonical(),
                                                                                     list("forward", forward_lineage, false),
                                                                                     list("backward", backward_lineage, false),
                                                                                     substitution.canonical(), context_id, regime.canonical(), scope.canonical()}));
}
std::string SolutionCandidate::canonical() const {
  return list("solution", {id, target.canonical(), list("forward", forward_lineage, false),
                             list("backward", backward_lineage, false), substitution.canonical(), context_id,
                             regime.canonical(), scope.canonical(), list("unresolved", canonical_values(unresolved_conditions,
                                                                                       [](const auto& item) { return item.canonical(); })),
                             semantic::to_string(status), complete ? "complete" : "open"});
}

std::string GoalLedgerRecord::canonical() const { return list("goal_ledger_record", {to_string(reason), subject_id, detail}); }
void GoalSearchLedger::record(const GoalLedgerRecord& record_value, bool retain_record) {
  ++counts[record_value.reason];
  if (retain_record) records.push_back(record_value);
  const auto compact = (record_digest.empty() ? "seed" : record_digest) + "|" + record_value.canonical();
  record_digest = semantic::deterministic_id("goal_ledger_digest", compact);
}
std::size_t GoalSearchLedger::count(GoalLedgerReason reason) const {
  const auto found = counts.find(reason);
  return found == counts.end() ? 0 : found->second;
}
std::string GoalSearchLedger::canonical() const {
  std::vector<std::string> values;
  for (const auto& [reason, count_value] : counts) values.push_back(list("count", {to_string(reason), std::to_string(count_value)}));
  return list("goal_ledger", {list("counts", values, false), record_digest,
                               list("records", canonical_values(records, [](const auto& item) { return item.canonical(); }), false)});
}

std::string GoalSearchResult::canonical() const {
  return list("goal_result", {scope.canonical(), target.canonical(), to_string(status), status_reason,
                               relative_complete ? "relative_complete" : "not_complete", ledger.canonical(),
                               list("goals", canonical_values(goal_states, [](const auto& item) { return item.canonical(); })),
                               list("forward", canonical_values(forward_states, [](const auto& item) { return item.canonical(); })),
                               list("meetings", canonical_values(meetings, [](const auto& item) { return item.canonical(); })),
                               list("solutions", canonical_values(solutions, [](const auto& item) { return item.canonical(); }))});
}

MatchResult match_expression(const ExpressionPtr& pattern, const Context& pattern_context,
                             const ExpressionPtr& candidate, const Theory& theory,
                             const Context& candidate_context) {
  return match_expression_internal(pattern, pattern_context, candidate, theory, candidate_context);
}

MatchResult match_judgment(const Judgment& pattern, const Context& pattern_context,
                           const Judgment& candidate, const Theory& theory,
                           const Context& candidate_context) {
  if (pattern.kind != candidate.kind || pattern.operands.size() != candidate.operands.size())
    return {MatchStatus::NoMatch, {}, "judgment kind or arity differs"};
  if (!pattern.context_id.empty() && !candidate.context_id.empty() && pattern.context_id != candidate.context_id)
    return {MatchStatus::NoMatch, {}, "judgment contexts differ"};
  const auto regime = pattern.regime.compare(candidate.regime);
  if (regime == RegimeCompatibility::Incompatible)
    return {MatchStatus::NoMatch, {}, "judgment regimes are incompatible"};
  if (regime == RegimeCompatibility::Unknown)
    return {MatchStatus::Unknown, {}, "judgment regime overlap is unknown"};
  const auto side = candidate_context.satisfies(pattern.side_conditions);
  if (side == RegimeCompatibility::Incompatible) return {MatchStatus::NoMatch, {}, "goal side conditions are violated"};
  if (side == RegimeCompatibility::Unknown) return {MatchStatus::Unknown, {}, "goal side conditions are unknown"};

  auto attempt = [&](bool reverse) {
    Matcher matcher{theory, pattern_context, candidate_context, {}, MatchStatus::Match, {}};
    for (std::size_t index = 0; index < pattern.operands.size(); ++index) {
      const auto candidate_index = reverse && pattern.operands.size() == 2 ? 1 - index : index;
      matcher.expression(pattern.operands[index], candidate.operands[candidate_index]);
    }
    return MatchResult{matcher.status, std::move(matcher.substitution), matcher.reason};
  };
  auto direct = attempt(false);
  if (direct.status == MatchStatus::Match) return direct;
  if (pattern.kind == JudgmentKind::Equality || pattern.kind == JudgmentKind::Equivalence) {
    auto reverse = attempt(true);
    if (reverse.status == MatchStatus::Match) return reverse;
    if (direct.status == MatchStatus::Unknown || reverse.status == MatchStatus::Unknown)
      return {MatchStatus::Unknown, {}, direct.reason.empty() ? reverse.reason : direct.reason};
  }
  return direct;
}

ExpressionPtr instantiate_expression(const ExpressionPtr& expression, const Substitution& substitution) {
  if (!expression) return nullptr;
  if (expression->kind == ExpressionKind::VariableReference) {
    const auto found = substitution.expressions.find(expression->reference_id);
    if (found != substitution.expressions.end()) return found->second;
  }
  Expression copy = *expression;
  for (auto& index : copy.indices) {
    if (index.kind != IndexTerm::Kind::Variable) continue;
    const auto found = substitution.indices.find(index.value);
    if (found != substitution.indices.end()) index = shift_index(found->second, index.offset);
  }
  for (auto& parameter : copy.parameters) {
    const auto found = substitution.parameters.find(parameter.name);
    if (found != substitution.parameters.end()) parameter.value = found->second;
  }
  for (auto& child : copy.children) child = instantiate_expression(child, substitution);
  copy.id = semantic::deterministic_id("expression", copy.canonical());
  return std::make_shared<const Expression>(std::move(copy));
}

Judgment instantiate_judgment(const Judgment& judgment, const Substitution& substitution) {
  auto result = judgment;
  for (auto& operand : result.operands) operand = instantiate_expression(operand, substitution);
  result.refresh_id();
  return result;
}

GoalSearchResult GoalSearchEngine::run(const Problem& input, GoalSearchOptions options) const {
  const auto started = std::chrono::steady_clock::now();
  GoalSearchResult result;
  Problem problem = input;
  result.scope = problem.scope;
  result.target = problem.target;

  std::string invalid_reason;
  if (!problem.valid(&invalid_reason)) {
    result.status = GoalSearchStatus::InvalidProblem;
    result.status_reason = invalid_reason;
    return result;
  }
  if (!validate_target(problem, result.status, result.status_reason)) return result;
  result.scope = problem.scope;

  auto root = GoalState{};
  root.target = problem.target;
  root.context = problem.context;
  root.reason = "root semantic target";
  root.refresh_id();
  append_goal_snapshot(result, root);
  Branch initial;
  initial.id = semantic::deterministic_id("goal_branch", problem.canonical());
  initial.open_goals = {root};
  std::vector<Branch> branches = {initial};

  auto facts = theory_forward_states(problem, result.metrics, result.ledger, options.retain_ledger_records);
  const auto fact_type_invalid = result.metrics.type_invalid;
  const auto fact_type_unknown = result.metrics.forward_type_unknown;
  result.metrics.backward_states_generated = 1;
  const auto backward_frontier_size = [](const std::vector<Branch>& current) {
    std::size_t total = 0;
    for (const auto& branch : current) total += branch.open_goals.size();
    return total;
  };
  std::vector<search::Construction> all_constructions;
  bool budget_hit = false;
  bool unknown_forward = false;
  for (std::size_t depth = 0; depth <= problem.scope.max_forward_depth; ++depth) {
    all_constructions = generate_forward_constructions(problem, depth);
    if (problem.scope.candidate_budget > 0 && all_constructions.size() > problem.scope.candidate_budget) {
      all_constructions.resize(problem.scope.candidate_budget);
      budget_hit = true;
      const auto pruned = generate_forward_constructions(problem, depth).size() - all_constructions.size();
      result.metrics.budget_pruned += pruned;
      for (std::size_t index = 0; index < pruned; ++index)
        result.ledger.record({GoalLedgerReason::BudgetPruned, problem.scope.quotient_scope.id,
                              "candidate budget removed one forward construction"}, options.retain_ledger_records);
    }
    auto quotient_scope = problem.scope.quotient_scope;
    quotient_scope.max_depth = depth;
    quotient_scope.candidate_budget = problem.scope.candidate_budget;
    quotient_scope.refresh_id();
    const auto quotient = search::QuotientSearchEngine{}.run(problem.theory, problem.context, quotient_scope, all_constructions);
    result.metrics.forward_exact_merges = 0;
    result.metrics.forward_canonical_merges = 0;
    result.metrics.forward_proven_equivalent_merges = 0;
    result.metrics.forward_symmetry_merges = 0;
    result.metrics.forward_known_consequence_merges = 0;
    std::size_t quotient_merge_count = 0;
    for (const auto& [reason, count] : quotient.ledger.counts) {
      switch (reason) {
        case search::ReductionReason::ExactDuplicate: result.metrics.forward_exact_merges = count; quotient_merge_count += count; break;
        case search::ReductionReason::CanonicalDuplicate: result.metrics.forward_canonical_merges = count; quotient_merge_count += count; break;
        case search::ReductionReason::ProvenEquivalent: result.metrics.forward_proven_equivalent_merges = count; quotient_merge_count += count; break;
        case search::ReductionReason::SymmetryEquivalent: result.metrics.forward_symmetry_merges = count; quotient_merge_count += count; break;
        case search::ReductionReason::KnownConsequence: result.metrics.forward_known_consequence_merges = count; quotient_merge_count += count; break;
        default: break;
      }
    }
    result.metrics.quotient_merges = quotient_merge_count;
    result.metrics.forward_constructions_considered = quotient.metrics.raw_constructions;
    result.metrics.forward_retained_classes = quotient.metrics.retained_classes;
    result.metrics.forward_type_invalid = fact_type_invalid + quotient.metrics.type_invalid;
    result.metrics.forward_type_unknown = fact_type_unknown + quotient.metrics.type_unknown;
    result.metrics.forward_lossy_reductions = quotient.metrics.lossy_reductions;
    result.metrics.forward_unresolved = quotient.metrics.unresolved_candidates;
    result.metrics.forward_peak_retained_frontier = quotient.metrics.peak_retained_frontier;
    result.metrics.forward_termination_status = search::to_string(quotient.termination);
    result.metrics.forward_quotient_runtime_ms = quotient.metrics.runtime_ms;
    result.metrics.peak_forward_frontier = quotient.metrics.retained_classes;
    for (const auto& [reason, count] : quotient.ledger.counts) {
      if (reason == search::ReductionReason::TypeInvalid)
        for (std::size_t index = 0; index < count; ++index)
          result.ledger.record({GoalLedgerReason::ForwardTypeInvalid, quotient.scope.id,
                                "Layer-16 quotient rejected an ill-typed construction"}, options.retain_ledger_records);
      if (reason == search::ReductionReason::Unknown)
        for (std::size_t index = 0; index < count; ++index)
          result.ledger.record({GoalLedgerReason::ForwardTypeUnknown, quotient.scope.id,
                                "Layer-16 quotient retained an unresolved construction"}, options.retain_ledger_records);
      if (reason == search::ReductionReason::ExactDuplicate || reason == search::ReductionReason::CanonicalDuplicate ||
          reason == search::ReductionReason::ProvenEquivalent || reason == search::ReductionReason::SymmetryEquivalent ||
          reason == search::ReductionReason::KnownConsequence)
        for (std::size_t index = 0; index < count; ++index)
          result.ledger.record({GoalLedgerReason::QuotientMerge, quotient.scope.id, search::to_string(reason)}, options.retain_ledger_records);
    }
    unknown_forward = fact_type_unknown > 0 || quotient.metrics.type_unknown > 0 || quotient.metrics.unresolved_candidates > 0;
    auto forward = facts;
    auto quotient_forward = forward_states_from_quotient(quotient, problem);
    forward.insert(forward.end(), quotient_forward.begin(), quotient_forward.end());
    result.metrics.forward_states_generated = forward.size();
    if (options.retain_forward_states) result.forward_states = forward;
    result.metrics.peak_backward_frontier = std::max(result.metrics.peak_backward_frontier, backward_frontier_size(branches));

    const bool final_round = depth == problem.scope.max_forward_depth;
    for (std::size_t iteration = 0; iteration <= problem.scope.max_backward_depth; ++iteration) {
      branches = advance_branches(branches, forward, problem, result, options, final_round);
      result.metrics.peak_backward_frontier = std::max(result.metrics.peak_backward_frontier, backward_frontier_size(branches));
      std::vector<SolutionCandidate> solutions;
      for (const auto& branch : branches)
        if (branch.open_goals.empty()) solutions.push_back(make_solution(problem, branch));
      std::sort(solutions.begin(), solutions.end(), [](const auto& left, const auto& right) { return left.id < right.id; });
      if (problem.policy.max_solutions > 0 && solutions.size() > problem.policy.max_solutions)
        solutions.resize(problem.policy.max_solutions);
      result.solutions = solutions;
      if (!solutions.empty() && (problem.policy.stop_after_first || budget_hit)) break;
    }
    if (!result.solutions.empty() && (problem.policy.stop_after_first || budget_hit)) break;
    if (problem.scope.max_total_steps > 0 && result.metrics.forward_states_generated + result.metrics.backward_states_generated >=
                                                   problem.scope.max_total_steps) {
      budget_hit = true;
      result.metrics.budget_pruned += 1;
      result.ledger.record({GoalLedgerReason::BudgetPruned, problem.scope.quotient_scope.id,
                            "total search step budget ended the run"}, options.retain_ledger_records);
      break;
    }
  }

  const auto elapsed = std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(
      std::chrono::steady_clock::now() - started);
  result.metrics.runtime_ms = elapsed.count();
  if (budget_hit || result.ledger.count(GoalLedgerReason::BudgetPruned) > 0) {
    result.status = GoalSearchStatus::BudgetEnded;
    result.status_reason = "explicit forward or total search budget ended the run";
    result.relative_complete = false;
  } else if (!result.solutions.empty()) {
    const bool unresolved = std::any_of(branches.begin(), branches.end(), [](const auto& branch) { return branch.unknown; });
    if (unresolved || unknown_forward) {
      result.status = GoalSearchStatus::IncompleteUnknown;
      result.status_reason = "a structural solution exists but another branch or forward state remains unknown";
      result.relative_complete = false;
    } else {
      result.status = result.solutions.size() > 1 ? GoalSearchStatus::MultipleStructuralSolutions
                                                  : GoalSearchStatus::SolvedStructurally;
      result.status_reason = "typed forward/backward frontier meeting completed";
      result.relative_complete = problem.policy.exhaustive && !problem.policy.stop_after_first;
    }
  } else if (std::any_of(branches.begin(), branches.end(), [](const auto& branch) { return branch.unknown; }) || unknown_forward) {
    result.status = GoalSearchStatus::IncompleteUnknown;
    result.status_reason = "unresolved typed or regime constraint remained in the relative search space";
    result.relative_complete = false;
  } else {
    result.status = GoalSearchStatus::NoSolutionInRelativeSpace;
    result.status_reason = "all forward constructions and safe backward alternatives in the recorded scope were exhausted";
    result.relative_complete = problem.policy.exhaustive;
  }
  std::sort(result.solutions.begin(), result.solutions.end(), [](const auto& left, const auto& right) { return left.id < right.id; });
  return result;
}


