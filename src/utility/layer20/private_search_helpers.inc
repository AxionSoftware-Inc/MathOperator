using namespace semantic;
using reasoning::GoalSearchResult;
using reasoning::GoalSearchStatus;
using reasoning::Problem;
using reasoning::GoalRule;

std::string token(const std::string& value) {
  return std::to_string(value.size()) + ":" + value;
}

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = false) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char character : value) {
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

Judgment definedness(const Context& context, ExpressionPtr expression) {
  Judgment result;
  result.kind = JudgmentKind::Definedness;
  result.context_id = context.id;
  result.regime = context.active_regime;
  result.operands = {std::move(expression)};
  result.status = EpistemicStatus::StructuralCandidate;
  result.refresh_id();
  return result;
}

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

Theory operator_theory(const std::vector<std::tuple<std::string, std::string, std::string>>& operators,
                       std::string version = "layer20-controlled-theory-v1") {
  Theory theory;
  theory.version = std::move(version);
  theory.provenance = "layer20-controlled-fixture";
  for (const auto& [id, domain, codomain] : operators) {
    OperatorDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.domain = TypeRef::named(domain);
    declaration.codomain = TypeRef::named(codomain);
    declaration.provenance = "layer20-controlled-fixture";
    theory.add_operator(std::move(declaration));
  }
  theory.refresh_id();
  return theory;
}

search::Construction construction(std::string rule, std::size_t depth, std::uint64_t ordinal,
                                   ExpressionPtr expression) {
  search::Construction result;
  result.grammar_rule = std::move(rule);
  result.depth = depth;
  result.ordinal = ordinal;
  result.expression = std::move(expression);
  result.refresh_id();
  return result;
}

std::vector<GoalRule> composition_rules(const Theory& theory, const Context& context) {
  std::vector<std::pair<TypeRef, TypeRef>> operator_types;
  for (const auto& [_, declaration] : theory.operators) {
    if (declaration.indexed() || !declaration.parameter_names.empty()) continue;
    const auto pair = std::make_pair(declaration.domain, declaration.codomain);
    if (std::none_of(operator_types.begin(), operator_types.end(), [&](const auto& existing) {
          return existing == pair;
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
              return existing == composed;
            })) {
          operator_types.push_back(composed);
          added = true;
        }
      }
    }
  }

  std::vector<GoalRule> result;
  std::size_t ordinal = 0;
  for (const auto& outer : operator_types) {
    for (const auto& inner : operator_types) {
      if (outer.first != inner.second) continue;
      GoalRule rule;
      rule.name = "layer20.defined-composition-decomposition-" + std::to_string(ordinal++);
      rule.direction = reasoning::RuleDirection::Backward;
      rule.soundness = reasoning::RuleSoundness::SufficientPrecondition;
      rule.pattern_context = context;
      rule.pattern_context.id.clear();
      VariableDeclaration outer_variable{"layer20.outer." + std::to_string(ordinal), "outer",
                                        TypeRef::operator_type(outer.first, outer.second)};
      VariableDeclaration inner_variable{"layer20.inner." + std::to_string(ordinal), "inner",
                                        TypeRef::operator_type(inner.first, inner.second)};
      rule.pattern_context.variables = {outer_variable, inner_variable};
      rule.pattern_context.refresh_id();
      const auto outer_expression = Expression::variable(outer_variable.id, outer_variable.type);
      const auto inner_expression = Expression::variable(inner_variable.id, inner_variable.type);
      rule.conclusion = definedness(rule.pattern_context,
                                    Expression::composition(outer_expression, inner_expression));
      rule.conclusion.context_id.clear();
      rule.conclusion.regime = context.active_regime;
      rule.conclusion.refresh_id();
      rule.premises = {definedness(rule.pattern_context, outer_expression),
                       definedness(rule.pattern_context, inner_expression)};
      for (auto& premise : rule.premises) {
        premise.context_id.clear();
        premise.regime = context.active_regime;
        premise.refresh_id();
      }
      rule.provenance.entries.push_back({"layer20.rule.defined-composition", "controlled-rule",
                                         theory.version, "generic typed composition precondition"});
      rule.refresh_id();
      result.push_back(std::move(rule));
    }
  }
  return result;
}

reasoning::GoalSearchScope scope_for(const Theory& theory, const Context& context,
                                     std::size_t depth, std::size_t budget = 0) {
  reasoning::GoalSearchScope scope;
  scope.quotient_scope.theory_id = theory.id;
  scope.quotient_scope.theory_version = theory.version;
  scope.quotient_scope.grammar_id = "layer20-forward-composition-v1";
  scope.quotient_scope.allowed_construction_kinds = {"atom", "composition"};
  scope.quotient_scope.max_depth = depth;
  scope.quotient_scope.candidate_budget = budget;
  scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  scope.quotient_scope.context_id = context.id;
  scope.quotient_scope.regime = context.active_regime;
  scope.quotient_scope.deterministic_seed = 20;
  scope.forward_grammar_id = "layer20-forward-composition-v1";
  scope.backward_rule_set_id = "layer20-generic-composition-rules-v1";
  scope.max_forward_depth = depth;
  scope.max_backward_depth = 6;
  scope.candidate_budget = budget;
  scope.quotient_scope.candidate_budget = budget;
  scope.refresh_id();
  return scope;
}

Problem variable_goal_problem(Theory theory, std::string variable_id, std::string variable_name,
                              const TypeRef& operator_type, std::size_t depth, std::size_t budget = 0) {
  auto context = empty_context();
  VariableDeclaration variable{std::move(variable_id), std::move(variable_name), operator_type};
  context.variables.push_back(variable);
  context.refresh_id();
  auto target = definedness(context, Expression::variable(variable.id, variable.type));
  Problem problem;
  problem.theory = std::move(theory);
  problem.context = context;
  problem.target = std::move(target);
  problem.scope = scope_for(problem.theory, problem.context, depth, budget);
  problem.rules = composition_rules(problem.theory, problem.context);
  problem.refresh_id();
  return problem;
}

Theory mask_target(Theory theory, const std::string& hidden_id, std::vector<std::string>& removed) {
  const auto operator_found = theory.operators.find(hidden_id);
  if (operator_found != theory.operators.end()) {
    removed.push_back("operator.id=" + hidden_id);
    removed.push_back("operator.name=" + operator_found->second.name);
    removed.push_back("operator.provenance=" + operator_found->second.provenance);
    theory.operators.erase(operator_found);
  }
  const auto fact_end = std::remove_if(theory.facts.begin(), theory.facts.end(), [&](const auto& fact) {
    if (fact.canonical().find(hidden_id) == std::string::npos) return false;
    removed.push_back("fact=" + fact.id);
    return true;
  });
  theory.facts.erase(fact_end, theory.facts.end());
  const auto rewrite_end = std::remove_if(theory.rewrite_rules.begin(), theory.rewrite_rules.end(),
                                           [&](const auto& rule) {
                                             if (rule.canonical().find(hidden_id) == std::string::npos) return false;
                                             removed.push_back("rewrite=" + rule.id);
                                             return true;
                                           });
  theory.rewrite_rules.erase(rewrite_end, theory.rewrite_rules.end());
  theory.refresh_id();
  return theory;
}

void add_hidden_identity(Theory& theory, const std::string& hidden_id,
                         const std::string& left_id, const std::string& right_id,
                         const Context& context) {
  auto fact = Judgment{};
  fact.kind = JudgmentKind::Equality;
  fact.context_id = context.id;
  fact.regime = context.active_regime;
  fact.operands = {Expression::operator_reference(hidden_id),
                   Expression::composition(Expression::operator_reference(left_id),
                                           Expression::operator_reference(right_id))};
  fact.rewrite_direction = RewriteDirection::Both;
  fact.status = EpistemicStatus::StructuralDerivation;
  fact.provenance.entries.push_back({"layer20.hidden-fixture.identity", "fixture", theory.version,
                                     "removed before the solver receives the Theory"});
  fact.refresh_id();
  theory.add_fact(std::move(fact));
  theory.refresh_id();
}

Theory opaque_transform(Theory theory, const std::map<std::string, std::string>& ids) {
  std::map<std::string, OperatorDeclaration> transformed;
  for (auto [id, declaration] : theory.operators) {
    const auto found = ids.find(id);
    if (found != ids.end()) {
      declaration.id = found->second;
      declaration.name = found->second;
    }
    transformed[declaration.id] = std::move(declaration);
  }
  theory.operators = std::move(transformed);
  theory.version = "layer20-opaque-theory-v1";
  theory.refresh_id();
  return theory;
}

