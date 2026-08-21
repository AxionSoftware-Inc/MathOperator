
using namespace semantic;

std::string token(const std::string& value) { return std::to_string(value.size()) + ":" + value; }

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

template <typename T, typename F>
std::vector<std::string> canonical_values(const std::vector<T>& values, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  if (sort_values) std::sort(result.begin(), result.end());
  return result;
}

std::string expression_canonical(const ExpressionPtr& expression) {
  return expression ? expression->canonical() : "null";
}

bool trusted_status(EpistemicStatus status) {
  return status == EpistemicStatus::StructuralDerivation ||
         status == EpistemicStatus::SymbolicVerification ||
         status == EpistemicStatus::FormalVerification;
}

bool trusted_equivalence_evidence(const Judgment& judgment) {
  return std::any_of(judgment.evidence.begin(), judgment.evidence.end(), [](const auto& evidence) {
    return evidence.type == "machine_executable_equality" || evidence.type == "symbolic_derivation" ||
           evidence.type == "formal_certificate";
  });
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const auto character : value) {
    switch (character) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << character; break;
    }
  }
  return out.str();
}

IndexTerm shift_index(const IndexTerm& base, int offset) {
  auto result = base;
  result.offset += offset;
  return result;
}

bool has_pattern_variable(const ExpressionPtr& expression, const Context& pattern_context) {
  if (!expression) return false;
  if (expression->kind == ExpressionKind::VariableReference && pattern_context.find_variable(expression->reference_id)) return true;
  return std::any_of(expression->children.begin(), expression->children.end(), [&](const auto& child) {
    return has_pattern_variable(child, pattern_context);
  });
}

struct Matcher {
  const Theory& theory;
  const Context& pattern_context;
  const Context& candidate_context;
  Substitution substitution;
  MatchStatus status{MatchStatus::Match};
  std::string reason;

  void no_match(std::string why) {
    if (status == MatchStatus::Match || status == MatchStatus::Unknown) {
      status = MatchStatus::NoMatch;
      reason = std::move(why);
    }
  }

  void unknown(std::string why) {
    if (status == MatchStatus::Match) {
      status = MatchStatus::Unknown;
      reason = std::move(why);
    }
  }

  void type_compatibility(const ExpressionPtr& pattern, const ExpressionPtr& candidate) {
    const auto candidate_type = semantic::type_check(candidate, theory, candidate_context);
    if (candidate_type.status == TypeCheckStatus::Invalid) {
      no_match("invalid term type");
      return;
    }
    if (candidate_type.status == TypeCheckStatus::Unknown) {
      unknown("term type is unknown");
      return;
    }
    if (has_pattern_variable(pattern, pattern_context)) return;
    const auto pattern_type = semantic::type_check(pattern, theory, pattern_context);
    if (pattern_type.status == TypeCheckStatus::Invalid) {
      no_match("invalid pattern type");
      return;
    }
    if (pattern_type.status == TypeCheckStatus::Unknown) {
      unknown("pattern type is unknown");
      return;
    }
    if (pattern_type.type != candidate_type.type) no_match("term types differ");
  }

  void index(const IndexTerm& pattern, const IndexTerm& candidate) {
    if (status == MatchStatus::NoMatch) return;
    if (pattern.kind == IndexTerm::Kind::Literal) {
      if (!(pattern == candidate)) no_match("index literal differs");
      return;
    }
    const auto found = substitution.indices.find(pattern.value);
    if (found == substitution.indices.end()) {
      auto binding = candidate;
      binding.offset -= pattern.offset;
      substitution.indices.emplace(pattern.value, std::move(binding));
      return;
    }
    if (!(shift_index(found->second, pattern.offset) == candidate)) no_match("index binding conflicts");
  }

  void expression(const ExpressionPtr& pattern, const ExpressionPtr& candidate) {
    if (status == MatchStatus::NoMatch) return;
    if (!pattern || !candidate) {
      if (pattern != candidate) no_match("null term mismatch");
      return;
    }
    if (pattern->kind == ExpressionKind::VariableReference && pattern_context.find_variable(pattern->reference_id)) {
      const auto* declaration = pattern_context.find_variable(pattern->reference_id);
      const auto candidate_type = semantic::type_check(candidate, theory, candidate_context);
      if (declaration->type.is_unknown() || candidate_type.status == TypeCheckStatus::Unknown) {
        unknown("metavariable or candidate type is unknown");
        return;
      }
      if (candidate_type.status == TypeCheckStatus::Invalid || candidate_type.type != declaration->type) {
        no_match("metavariable type constraint is violated");
        return;
      }
      const auto found = substitution.expressions.find(pattern->reference_id);
      if (found == substitution.expressions.end()) substitution.expressions.emplace(pattern->reference_id, candidate);
      else if (expression_canonical(found->second) != expression_canonical(candidate)) no_match("term binding conflicts");
      return;
    }
    if (pattern->kind != candidate->kind || pattern->reference_id != candidate->reference_id ||
        pattern->literal_value != candidate->literal_value || pattern->declared_type != candidate->declared_type ||
        pattern->indices.size() != candidate->indices.size() || pattern->parameters.size() != candidate->parameters.size() ||
        pattern->children.size() != candidate->children.size()) {
      no_match("expression shape differs");
      return;
    }
    for (std::size_t index_value = 0; index_value < pattern->indices.size(); ++index_value)
      index(pattern->indices[index_value], candidate->indices[index_value]);
    for (std::size_t parameter = 0; parameter < pattern->parameters.size(); ++parameter) {
      if (pattern->parameters[parameter].name != candidate->parameters[parameter].name ||
          pattern->parameters[parameter].value != candidate->parameters[parameter].value)
        no_match("parameter differs");
    }
    for (std::size_t child = 0; child < pattern->children.size(); ++child) expression(pattern->children[child], candidate->children[child]);
    if (status != MatchStatus::NoMatch) type_compatibility(pattern, candidate);
  }
};

MatchResult match_expression_internal(const ExpressionPtr& pattern, const Context& pattern_context,
                                      const ExpressionPtr& candidate, const Theory& theory,
                                      const Context& candidate_context) {
  Matcher matcher{theory, pattern_context, candidate_context, {}, MatchStatus::Match, {}};
  matcher.expression(pattern, candidate);
  return {matcher.status, std::move(matcher.substitution), matcher.reason};
}

bool merge_substitution(Substitution& destination, const Substitution& source) {
  for (const auto& [name, expression] : source.expressions) {
    const auto found = destination.expressions.find(name);
    if (found != destination.expressions.end() && expression_canonical(found->second) != expression_canonical(expression)) return false;
    destination.expressions[name] = expression;
  }
  for (const auto& [name, index] : source.indices) {
    const auto found = destination.indices.find(name);
    if (found != destination.indices.end() && !(found->second == index)) return false;
    destination.indices[name] = index;
  }
  for (const auto& [name, value] : source.parameters) {
    const auto found = destination.parameters.find(name);
    if (found != destination.parameters.end() && found->second != value) return false;
    destination.parameters[name] = value;
  }
  return true;
}

ConstraintState evaluate_constraint(const Constraint& constraint, const Context& context) {
  const auto result = context.satisfies({constraint});
  if (result == RegimeCompatibility::Compatible)
    return {constraint, ConstraintStatus::Satisfied, "context satisfies the rule condition"};
  if (result == RegimeCompatibility::Incompatible)
    return {constraint, ConstraintStatus::Violated, "context violates the rule condition"};
  return {constraint, ConstraintStatus::Unknown, "rule condition is unresolved in the context"};
}

std::vector<ConstraintState> evaluate_constraints(const std::vector<Constraint>& constraints, const Context& context) {
  std::vector<ConstraintState> result;
  for (const auto& constraint : constraints) result.push_back(evaluate_constraint(constraint, context));
  return result;
}

Judgment definedness(const Context& context, ExpressionPtr expression, const ValidityRegime& regime = {}) {
  Judgment result;
  result.kind = JudgmentKind::Definedness;
  result.context_id = context.id;
  result.regime = regime;
  result.operands = {std::move(expression)};
  result.status = EpistemicStatus::StructuralCandidate;
  result.refresh_id();
  return result;
}

search::Construction make_construction(std::string rule, std::size_t depth, std::uint64_t ordinal, ExpressionPtr expression) {
  search::Construction result;
  result.grammar_rule = std::move(rule);
  result.depth = depth;
  result.ordinal = ordinal;
  result.expression = std::move(expression);
  result.refresh_id();
  return result;
}

std::vector<search::Construction> generate_forward_constructions(const Problem& problem, std::size_t max_depth) {
  std::vector<search::Construction> all = problem.forward_seed_constructions;
  std::vector<search::Construction> level;
  for (const auto& seed : problem.forward_seed_constructions)
    if (seed.depth == 0) level.push_back(seed);
  std::uint64_t ordinal = static_cast<std::uint64_t>(all.size());
  if (problem.forward_seed_constructions.empty()) {
    for (const auto& [id, declaration] : problem.theory.operators) {
      if (declaration.indexed() || !declaration.parameter_names.empty()) continue;
      auto atom = make_construction("atom", 0, ordinal++, Expression::operator_reference(id));
      all.push_back(atom);
      level.push_back(std::move(atom));
    }
  }
  std::vector<search::Construction> cumulative = level;
  for (const auto& seed : problem.forward_seed_constructions)
    if (seed.depth > 0 && seed.depth <= max_depth) cumulative.push_back(seed);
  for (std::size_t depth = 1; depth <= max_depth; ++depth) {
    std::vector<search::Construction> next;
    for (const auto& outer : cumulative) {
      for (const auto& inner : cumulative) {
        if (1 + std::max(outer.depth, inner.depth) != depth) continue;
        auto expression = Expression::composition(outer.expression, inner.expression);
        next.push_back(make_construction("composition", depth, ordinal++, std::move(expression)));
      }
    }
    all.insert(all.end(), next.begin(), next.end());
    cumulative.insert(cumulative.end(), next.begin(), next.end());
  }
  return all;
}

std::vector<ForwardState> forward_states_from_quotient(const search::QuotientSearchResult& quotient,
                                                       const Problem& problem) {
  std::vector<ForwardState> result;
  for (const auto& equivalence_class : quotient.classes) {
    auto judgment = definedness(problem.context, equivalence_class.representative.expression, problem.context.active_regime);
    judgment.status = equivalence_class.type_status == TypeCheckStatus::Valid
                          ? EpistemicStatus::StructuralCandidate
                          : EpistemicStatus::Unresolved;
    judgment.provenance.entries.push_back({equivalence_class.id, "layer16-quotient", problem.theory.version,
                                            "forward quotient representative"});
    judgment.refresh_id();
    ForwardState state;
    state.judgment = std::move(judgment);
    state.construction = equivalence_class.representative;
    state.lineage = {equivalence_class.id, equivalence_class.representative.id};
    state.depth = equivalence_class.representative.depth;
    state.reason = "Layer-16 quotient representative";
    state.refresh_id();
    result.push_back(std::move(state));
  }
  return result;
}

bool forward_fact_eligible(const Judgment& fact, const Theory& theory, const Context& context) {
  if (fact.kind == JudgmentKind::Equality) {
    const auto safety = semantic::rewrite_safety(fact, theory, context);
    return safety.safety == semantic::RewriteSafety::Allowed;
  }
  if (fact.kind == JudgmentKind::Equivalence) {
    if (fact.operands.size() != 2 ||
        context.active_regime.compare(fact.regime) == RegimeCompatibility::Incompatible)
      return false;
    const auto left = semantic::type_check(fact.operands[0], theory, context);
    const auto right = semantic::type_check(fact.operands[1], theory, context);
    if (left.status != TypeCheckStatus::Valid || right.status != TypeCheckStatus::Valid || left.type != right.type)
      return false;
    if (context.satisfies(fact.side_conditions) != RegimeCompatibility::Compatible) return false;
    return trusted_status(fact.status) || trusted_equivalence_evidence(fact);
  }
  return true;
}

std::vector<ForwardState> theory_forward_states(const Problem& problem, GoalSearchMetrics& metrics,
                                                GoalSearchLedger& ledger, bool retain_records) {
  std::vector<ForwardState> result;
  for (const auto& fact : problem.theory.facts) {
    const auto regime = problem.context.active_regime.compare(fact.regime);
    if (regime == RegimeCompatibility::Incompatible) {
      ++metrics.regime_invalid;
      ledger.record({GoalLedgerReason::RegimeInvalid, fact.id, "theory fact regime is incompatible"}, retain_records);
      continue;
    }
    bool invalid = false;
    bool unknown = false;
    for (const auto& operand : fact.operands) {
      const auto type = semantic::type_check(operand, problem.theory, problem.context);
      invalid |= type.status == TypeCheckStatus::Invalid;
      unknown |= type.status == TypeCheckStatus::Unknown;
    }
    if (invalid) {
      ++metrics.type_invalid;
      ledger.record({GoalLedgerReason::TypeInvalid, fact.id, "theory fact operand is ill-typed"}, retain_records);
      continue;
    }
    if (unknown) ++metrics.forward_type_unknown;
    if (!forward_fact_eligible(fact, problem.theory, problem.context)) continue;
    ForwardState state;
    state.id = semantic::deterministic_id("forward_fact_state", fact.id + "|" + problem.context.id);
    state.judgment = fact;
    state.lineage = {fact.id};
    state.reason = "trusted or explicitly represented Theory fact";
    result.push_back(std::move(state));
    ++metrics.forward_states_generated;
    ledger.record({GoalLedgerReason::ForwardFactGenerated, fact.id, "Theory fact entered forward frontier"}, retain_records);
  }
  return result;
}

bool target_kind_is_exact(const Judgment& target) {
  return target.kind == JudgmentKind::Equality || target.kind == JudgmentKind::Equivalence;
}

std::vector<GoalState> instantiate_subgoals(const GoalRule& rule, const MatchResult& match,
                                            const GoalState& parent, const std::string& branch_id,
                                            const std::vector<ConstraintState>& conditions) {
  std::vector<GoalState> result;
  for (std::size_t index = 0; index < rule.premises.size(); ++index) {
    GoalState child;
    child.target = instantiate_judgment(rule.premises[index], match.substitution);
    child.context = parent.context;
    child.depth = parent.depth + 1;
    child.parent_goal_id = parent.id;
    child.rule_used = rule.id;
    child.constraints = conditions;
    child.provenance = rule.provenance;
    child.reason = "generated by explicit backward rule " + rule.id;
    child.id = semantic::deterministic_id("goal_state", branch_id + "|" + parent.id + "|" + rule.id + "|" +
                                                        std::to_string(index) + "|" + child.target.canonical());
    result.push_back(std::move(child));
  }
  return result;
}

struct Branch {
  SemanticId id;
  std::vector<GoalState> open_goals;
  std::vector<SemanticId> backward_lineage;
  std::vector<MeetRecord> meetings;
  Substitution substitution;
  bool unknown{false};
  bool no_solution{false};
  bool unsupported{false};
};

void append_goal_snapshot(GoalSearchResult& result, const GoalState& goal) { result.goal_states.push_back(goal); }

bool safe_meet(const GoalState& goal, const ForwardState& forward, const Problem& problem, MatchResult& match) {
  if (target_kind_is_exact(goal.target) && !forward_fact_eligible(forward.judgment, problem.theory, goal.context)) return false;
  match = match_judgment(goal.target, goal.context, forward.judgment, problem.theory, goal.context);
  return true;
}

void add_meet(GoalSearchResult& result, const GoalState& goal, const ForwardState& forward,
              MatchResult match, Branch& branch, const GoalSearchOptions& options) {
  MeetRecord meeting;
  meeting.goal_id = goal.id;
  meeting.forward_state_id = forward.id;
  meeting.match = std::move(match);
  meeting.context_id = goal.context.id;
  meeting.regime_id = goal.context.active_regime.id;
  meeting.reason = "typed context/regime-compatible frontier meeting";
  meeting.refresh_id();
  branch.meetings.push_back(meeting);
  if (options.max_meet_records == 0 || result.meetings.size() < options.max_meet_records)
    result.meetings.push_back(meeting);
}

SolutionCandidate make_solution(const Problem& problem, const Branch& branch) {
  SolutionCandidate solution;
  solution.target = problem.target;
  solution.forward_lineage.reserve(branch.meetings.size());
  for (const auto& meeting : branch.meetings) solution.forward_lineage.push_back(meeting.forward_state_id);
  solution.backward_lineage = branch.backward_lineage;
  solution.substitution = branch.substitution;
  solution.context_id = problem.context.id;
  solution.regime = problem.context.active_regime;
  solution.scope = problem.scope;
  solution.status = EpistemicStatus::StructuralCandidate;
  solution.complete = true;
  solution.refresh_id();
  return solution;
}

std::vector<Branch> advance_branches(const std::vector<Branch>& branches, const std::vector<ForwardState>& forward,
                                     const Problem& problem, GoalSearchResult& result,
                                     const GoalSearchOptions& options, bool final_round) {
  std::vector<Branch> next;
  for (const auto& branch : branches) {
    if (branch.open_goals.empty()) {
      next.push_back(branch);
      continue;
    }
    const auto& goal = branch.open_goals.front();
    std::vector<std::pair<const ForwardState*, MatchResult>> matches;
    bool unknown_match = false;
    for (const auto& candidate : forward) {
      MatchResult match;
      ++result.metrics.frontier_meetings_attempted;
      result.ledger.record({GoalLedgerReason::FrontierMeetingAttempted, goal.id, "forward/backward match attempted"},
                           options.retain_ledger_records);
      if (!safe_meet(goal, candidate, problem, match)) {
        ++result.metrics.rejected_meetings;
        result.ledger.record({GoalLedgerReason::RejectedMeeting, goal.id,
                              "meeting rejected by exact-fact safety gate"}, options.retain_ledger_records);
        continue;
      }
      if (match.status == MatchStatus::Match) {
        matches.emplace_back(&candidate, std::move(match));
      } else if (match.status == MatchStatus::Unknown) {
        unknown_match = true;
        ++result.metrics.constraint_unknown;
        result.ledger.record({GoalLedgerReason::ConstraintUnknown, goal.id,
                              "frontier matcher returned UNKNOWN"}, options.retain_ledger_records);
      } else {
        ++result.metrics.rejected_meetings;
        result.ledger.record({GoalLedgerReason::RejectedMeeting, goal.id,
                              "typed frontier matcher returned NO_MATCH"}, options.retain_ledger_records);
      }
    }

    std::vector<std::tuple<const GoalRule*, MatchResult, std::vector<ConstraintState>>> rules;
    for (const auto& rule : problem.rules) {
      if (!rule.backward_safe()) {
        result.ledger.record({GoalLedgerReason::UnsupportedRule, rule.id,
                              "rule is not an explicit safe backward rule"}, options.retain_ledger_records);
        continue;
      }
      MatchResult match;
      const auto rule_regime = goal.context.active_regime.compare(rule.regime);
      if (rule_regime == RegimeCompatibility::Incompatible) {
        ++result.metrics.regime_invalid;
        result.ledger.record({GoalLedgerReason::RegimeInvalid, rule.id,
                              "backward rule regime is incompatible"}, options.retain_ledger_records);
        continue;
      }
      if (rule_regime == RegimeCompatibility::Unknown) {
        unknown_match = true;
        ++result.metrics.constraint_unknown;
        result.ledger.record({GoalLedgerReason::ConstraintUnknown, rule.id,
                              "backward rule regime overlap is UNKNOWN"}, options.retain_ledger_records);
        continue;
      }
      match = match_judgment(rule.conclusion, rule.pattern_context, goal.target, problem.theory, goal.context);
      if (match.status == MatchStatus::Unknown) {
        unknown_match = true;
        ++result.metrics.constraint_unknown;
        result.ledger.record({GoalLedgerReason::ConstraintUnknown, rule.id,
                              "backward rule conclusion matcher returned UNKNOWN"}, options.retain_ledger_records);
        continue;
      }
      if (match.status != MatchStatus::Match) {
        result.ledger.record({GoalLedgerReason::NoMatch, rule.id,
                              "backward rule conclusion returned NO_MATCH"}, options.retain_ledger_records);
        continue;
      }
      auto conditions = evaluate_constraints(rule.conditions, goal.context);
      bool violated = false;
      bool unresolved = false;
      for (const auto& condition : conditions) {
        violated |= condition.status == ConstraintStatus::Violated;
        unresolved |= condition.status == ConstraintStatus::Unknown;
      }
      if (violated) {
        ++result.metrics.regime_invalid;
        result.ledger.record({GoalLedgerReason::RegimeInvalid, rule.id,
                              "backward rule side condition is violated"}, options.retain_ledger_records);
        continue;
      }
      if (unresolved) {
        unknown_match = true;
        ++result.metrics.constraint_unknown;
        result.ledger.record({GoalLedgerReason::ConstraintUnknown, rule.id,
                              "backward rule side condition is UNKNOWN"}, options.retain_ledger_records);
        continue;
      }
      rules.emplace_back(&rule, std::move(match), std::move(conditions));
    }

    for (std::size_t index = 0; index < matches.size(); ++index) {
      Branch solved = branch;
      solved.open_goals.erase(solved.open_goals.begin());
      if (!merge_substitution(solved.substitution, matches[index].second.substitution)) continue;
      auto satisfied = goal;
      satisfied.status = GoalStatus::Satisfied;
      satisfied.reason = "matched a forward frontier state through typed unification";
      append_goal_snapshot(result, satisfied);
      add_meet(result, goal, *matches[index].first, matches[index].second, solved, options);
      ++result.metrics.successful_meetings;
      result.ledger.record({GoalLedgerReason::SuccessfulMeeting, goal.id, "goal satisfied by forward state"},
                           options.retain_ledger_records);
      next.push_back(std::move(solved));
      if (problem.policy.stop_after_first) break;
    }

    for (std::size_t index = 0; index < rules.size(); ++index) {
      const auto& rule = *std::get<0>(rules[index]);
      const auto& match = std::get<1>(rules[index]);
      const auto& conditions = std::get<2>(rules[index]);
      const auto children = instantiate_subgoals(rule, match, goal, branch.id + "|" + rule.id, conditions);
      if (children.empty()) continue;
      Branch decomposed = branch;
      decomposed.open_goals.erase(decomposed.open_goals.begin());
      auto parent = goal;
      parent.status = GoalStatus::Decomposed;
      parent.generated_subgoals.clear();
      for (const auto& child : children) parent.generated_subgoals.push_back(child.id);
      parent.reason = "explicit backward AND decomposition; no conclusion reversal was inferred";
      append_goal_snapshot(result, parent);
      decomposed.open_goals.insert(decomposed.open_goals.begin(), children.begin(), children.end());
      decomposed.backward_lineage.push_back(parent.id);
      decomposed.backward_lineage.push_back(rule.id);
      for (const auto& child : children) append_goal_snapshot(result, child);
      result.metrics.backward_states_generated += children.size();
      ++result.metrics.goal_decompositions;
      result.ledger.record({GoalLedgerReason::GoalDecomposition, rule.id, "safe rule generated explicit AND subgoals"},
                           options.retain_ledger_records);
      next.push_back(std::move(decomposed));
    }

    if (matches.empty() && rules.empty()) {
      Branch waiting = branch;
      waiting.unknown = waiting.unknown || unknown_match;
      if (final_round) {
        if (waiting.unknown) {
          auto blocked = goal;
          blocked.status = GoalStatus::BlockedUnknown;
          blocked.reason = "typed meeting or prerequisite decision remained unknown";
          append_goal_snapshot(result, blocked);
          ++result.metrics.unresolved_goals;
          result.ledger.record({GoalLedgerReason::UnresolvedGoal, goal.id, blocked.reason}, options.retain_ledger_records);
        } else {
          auto unsupported = goal;
          unsupported.status = GoalStatus::Unsupported;
          unsupported.reason = "no forward match or admissible backward rule in the relative scope";
          append_goal_snapshot(result, unsupported);
          waiting.no_solution = true;
          waiting.unsupported = true;
          result.ledger.record({GoalLedgerReason::NoMatch, goal.id, unsupported.reason}, options.retain_ledger_records);
        }
      }
      next.push_back(std::move(waiting));
    }
  }
  std::sort(next.begin(), next.end(), [](const auto& left, const auto& right) { return left.id < right.id; });
  return next;
}

bool validate_target(const Problem& problem, GoalSearchStatus& status, std::string& reason) {
  const auto& target = problem.target;
  if (!target.context_id.empty() && target.context_id != problem.context.id) {
    status = GoalSearchStatus::InvalidProblem;
    reason = "target context does not match problem context";
    return false;
  }
  const auto regime = problem.context.active_regime.compare(target.regime);
  if (regime == RegimeCompatibility::Incompatible) {
    status = GoalSearchStatus::InvalidProblem;
    reason = "target validity regime is incompatible with problem context";
    return false;
  }
  if (regime == RegimeCompatibility::Unknown) {
    status = GoalSearchStatus::UnderSpecified;
    reason = "target/context validity overlap is unknown";
    return false;
  }
  std::size_t expected = 0;
  switch (target.kind) {
    case JudgmentKind::Definedness:
    case JudgmentKind::Membership:
    case JudgmentKind::Inclusion:
      expected = 1; break;
    case JudgmentKind::Equality:
    case JudgmentKind::Equivalence:
    case JudgmentKind::Implication:
    case JudgmentKind::Commutation:
    case JudgmentKind::InverseLaw:
    case JudgmentKind::Annihilation:
    case JudgmentKind::Nilpotence:
    case JudgmentKind::Approximation:
    case JudgmentKind::Correspondence:
    case JudgmentKind::Analogy:
    case JudgmentKind::GenericRelation:
    case JudgmentKind::Decomposition:
      expected = target.operands.size(); break;
  }
  if (target.operands.size() != expected || expected == 0) {
    status = GoalSearchStatus::InvalidProblem;
    reason = "target has an unsupported or malformed operand shape";
    return false;
  }
  for (const auto& operand : target.operands) {
    const auto typed = semantic::type_check(operand, problem.theory, problem.context);
    if (typed.status == TypeCheckStatus::Invalid) {
      status = GoalSearchStatus::InvalidProblem;
      reason = "target contains an ill-typed expression";
      return false;
    }
    if (typed.status == TypeCheckStatus::Unknown) {
      const bool declared_variable = operand && operand->kind == ExpressionKind::VariableReference &&
                                     problem.context.find_variable(operand->reference_id) != nullptr;
      if (!declared_variable) {
        status = GoalSearchStatus::UnderSpecified;
        reason = "target contains an expression with unknown type";
        return false;
      }
    }
  }
  if (target.kind == JudgmentKind::Equality || target.kind == JudgmentKind::Equivalence) {
    const auto left = semantic::type_check(target.operands[0], problem.theory, problem.context);
    const auto right = semantic::type_check(target.operands[1], problem.theory, problem.context);
    if (left.status == TypeCheckStatus::Unknown || right.status == TypeCheckStatus::Unknown) {
      status = GoalSearchStatus::UnderSpecified;
      reason = "equality target type is unknown";
      return false;
    }
    if (left.status != TypeCheckStatus::Valid || right.status != TypeCheckStatus::Valid || left.type != right.type) {
      status = GoalSearchStatus::InvalidProblem;
      reason = "equality target operands are not equally typed";
      return false;
    }
  }
  const auto conditions = problem.context.satisfies(target.side_conditions);
  if (conditions == RegimeCompatibility::Incompatible) {
    status = GoalSearchStatus::InvalidProblem;
    reason = "target side conditions are incompatible";
    return false;
  }
  if (conditions == RegimeCompatibility::Unknown) {
    status = GoalSearchStatus::UnderSpecified;
    reason = "target side conditions are unknown";
    return false;
  }
  return true;
}


