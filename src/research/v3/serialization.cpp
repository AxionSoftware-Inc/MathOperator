#include "opforge/research/v3/serialization.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <sstream>
#include <string_view>
#include <utility>

namespace opforge::research::v3 {
namespace {

struct Writer {
  std::string data;

  void value(const std::string& item) {
    data += std::to_string(item.size());
    data.push_back(':');
    data += item;
  }
  void number(std::size_t item) { value(std::to_string(item)); }
  void boolean(bool item) { value(item ? "1" : "0"); }
};

struct Reader {
  std::string_view data;
  std::size_t position{0};
  std::string error;

  std::string value() {
    const auto separator = data.find(':', position);
    if (separator == std::string_view::npos) {
      error = "missing length delimiter";
      return {};
    }
    std::size_t length = 0;
    try {
      length = static_cast<std::size_t>(std::stoull(std::string(data.substr(position, separator - position))));
    } catch (...) {
      error = "invalid length prefix";
      return {};
    }
    position = separator + 1;
    if (length > data.size() - position) {
      error = "length-prefixed field exceeds payload";
      return {};
    }
    const auto result = std::string(data.substr(position, length));
    position += length;
    return result;
  }
  std::size_t number() {
    const auto raw = value();
    if (!error.empty()) return 0;
    try {
      return static_cast<std::size_t>(std::stoull(raw));
    } catch (...) {
      error = "invalid numeric field";
      return 0;
    }
  }
  bool boolean() {
    const auto raw = value();
    if (raw == "1") return true;
    if (raw == "0") return false;
    error = "invalid boolean field";
    return false;
  }
  bool good() const { return error.empty(); }
};

template <typename T, typename F>
std::vector<T> ordered(const std::vector<T>& input, F canonical) {
  auto values = input;
  std::sort(values.begin(), values.end(), [&](const auto& left, const auto& right) {
    return canonical(left) < canonical(right);
  });
  return values;
}

void write_strings(Writer& writer, const std::vector<std::string>& values, bool sort_values = true) {
  auto copy = values;
  if (sort_values) std::sort(copy.begin(), copy.end());
  writer.number(copy.size());
  for (const auto& value : copy) writer.value(value);
}

void write_relation_contracts(Writer& writer, const std::vector<RelationContract>& contracts) {
  auto ordered_contracts = ordered(contracts, [](const auto& value) { return value.canonical(); });
  writer.number(ordered_contracts.size());
  for (const auto& contract : ordered_contracts) {
    writer.value(contract.relation_name);
    writer.value(contract.canonical_name);
    writer.number(static_cast<std::size_t>(contract.kind));
    write_strings(writer, contract.usable_rule_ids);
    writer.value(contract.provenance);
  }
}

std::vector<std::string> read_strings(Reader& reader) {
  std::vector<std::string> values;
  const auto count = reader.number();
  values.reserve(count);
  for (std::size_t index = 0; index < count && reader.good(); ++index) values.push_back(reader.value());
  return values;
}

std::vector<RelationContract> read_relation_contracts(Reader& reader) {
  std::vector<RelationContract> contracts;
  const auto count = reader.number();
  contracts.reserve(count);
  for (std::size_t index = 0; index < count && reader.good(); ++index) {
    RelationContract contract;
    contract.relation_name = reader.value();
    contract.canonical_name = reader.value();
    contract.kind = static_cast<RelationContractKind>(reader.number());
    contract.usable_rule_ids = read_strings(reader);
    contract.provenance = reader.value();
    contracts.push_back(std::move(contract));
  }
  return contracts;
}

void write_type_ref(Writer& writer, const semantic::TypeRef& type) {
  writer.value(type.constructor);
  auto args = ordered(type.arguments, [](const auto& value) { return value.canonical(); });
  writer.number(args.size());
  for (const auto& arg : args) {
    writer.number(static_cast<std::size_t>(arg.kind));
    writer.value(arg.value);
    writer.number(static_cast<std::size_t>(arg.offset));
  }
}

semantic::TypeRef read_type_ref(Reader& reader) {
  semantic::TypeRef type;
  type.constructor = reader.value();
  const auto count = reader.number();
  type.arguments.reserve(count);
  for (std::size_t index = 0; index < count && reader.good(); ++index) {
    semantic::TypeArgument arg;
    arg.kind = static_cast<semantic::TypeArgument::Kind>(reader.number());
    arg.value = reader.value();
    arg.offset = static_cast<int>(reader.number());
    type.arguments.push_back(std::move(arg));
  }
  return type;
}

void write_constraint(Writer& writer, const semantic::Constraint& constraint) {
  writer.number(static_cast<std::size_t>(constraint.kind));
  writer.number(static_cast<std::size_t>(constraint.relation));
  writer.value(constraint.key);
  writer.value(constraint.value);
}

semantic::Constraint read_constraint(Reader& reader) {
  semantic::Constraint constraint;
  constraint.kind = static_cast<semantic::ConstraintKind>(reader.number());
  constraint.relation = static_cast<semantic::ConstraintRelation>(reader.number());
  constraint.key = reader.value();
  constraint.value = reader.value();
  return constraint;
}

void write_regime(Writer& writer, const semantic::ValidityRegime& regime) {
  auto values = ordered(regime.constraints, [](const auto& value) { return value.canonical(); });
  writer.number(values.size());
  for (const auto& value : values) write_constraint(writer, value);
}

semantic::ValidityRegime read_regime(Reader& reader) {
  semantic::ValidityRegime regime;
  const auto count = reader.number();
  regime.constraints.reserve(count);
  for (std::size_t index = 0; index < count && reader.good(); ++index) regime.constraints.push_back(read_constraint(reader));
  regime.refresh_id();
  return regime;
}

void write_provenance(Writer& writer, const semantic::Provenance& provenance) {
  auto entries = ordered(provenance.entries, [](const auto& value) { return value.canonical(); });
  writer.number(entries.size());
  for (const auto& entry : entries) {
    writer.value(entry.source_id);
    writer.value(entry.source_kind);
    writer.value(entry.version);
    writer.value(entry.detail);
  }
}

semantic::Provenance read_provenance(Reader& reader) {
  semantic::Provenance provenance;
  const auto count = reader.number();
  provenance.entries.reserve(count);
  for (std::size_t index = 0; index < count && reader.good(); ++index) {
    semantic::ProvenanceEntry entry;
    entry.source_id = reader.value();
    entry.source_kind = reader.value();
    entry.version = reader.value();
    entry.detail = reader.value();
    provenance.entries.push_back(std::move(entry));
  }
  return provenance;
}

void write_expression(Writer& writer, const semantic::ExpressionPtr& expression) {
  writer.boolean(static_cast<bool>(expression));
  if (!expression) return;
  writer.number(static_cast<std::size_t>(expression->kind));
  writer.value(expression->reference_id);
  writer.value(expression->literal_value);
  write_type_ref(writer, expression->declared_type);
  writer.number(expression->indices.size());
  for (const auto& index : expression->indices) {
    writer.number(static_cast<std::size_t>(index.kind));
    writer.value(index.value);
    writer.number(static_cast<std::size_t>(index.offset));
  }
  auto parameters = ordered(expression->parameters, [](const auto& value) { return value.canonical(); });
  writer.number(parameters.size());
  for (const auto& parameter : parameters) {
    writer.value(parameter.name);
    writer.value(parameter.value);
  }
  writer.number(expression->children.size());
  for (const auto& child : expression->children) write_expression(writer, child);
}

semantic::ExpressionPtr read_expression(Reader& reader) {
  if (!reader.boolean()) return {};
  semantic::Expression expression;
  expression.kind = static_cast<semantic::ExpressionKind>(reader.number());
  expression.reference_id = reader.value();
  expression.literal_value = reader.value();
  expression.declared_type = read_type_ref(reader);
  const auto index_count = reader.number();
  expression.indices.reserve(index_count);
  for (std::size_t index = 0; index < index_count && reader.good(); ++index) {
    semantic::IndexTerm term;
    term.kind = static_cast<semantic::IndexTerm::Kind>(reader.number());
    term.value = reader.value();
    term.offset = static_cast<int>(reader.number());
    expression.indices.push_back(std::move(term));
  }
  const auto parameter_count = reader.number();
  expression.parameters.reserve(parameter_count);
  for (std::size_t index = 0; index < parameter_count && reader.good(); ++index) {
    semantic::ParameterValue parameter;
    parameter.name = reader.value();
    parameter.value = reader.value();
    expression.parameters.push_back(std::move(parameter));
  }
  const auto child_count = reader.number();
  expression.children.reserve(child_count);
  for (std::size_t index = 0; index < child_count && reader.good(); ++index) {
    expression.children.push_back(read_expression(reader));
  }
  expression.id = semantic::deterministic_id("expression", expression.canonical());
  return std::make_shared<const semantic::Expression>(std::move(expression));
}

void write_judgment(Writer& writer, const semantic::Judgment& judgment) {
  writer.number(static_cast<std::size_t>(judgment.kind));
  writer.value(judgment.context_id);
  write_regime(writer, judgment.regime);
  writer.value(judgment.relation_name);
  writer.value(judgment.legacy_payload);
  writer.number(static_cast<std::size_t>(judgment.rewrite_direction));
  writer.number(judgment.operands.size());
  for (const auto& operand : judgment.operands) write_expression(writer, operand);
  auto conditions = ordered(judgment.side_conditions, [](const auto& value) { return value.canonical(); });
  writer.number(conditions.size());
  for (const auto& condition : conditions) write_constraint(writer, condition);
}

semantic::Judgment read_judgment(Reader& reader) {
  semantic::Judgment judgment;
  judgment.kind = static_cast<semantic::JudgmentKind>(reader.number());
  judgment.context_id = reader.value();
  judgment.regime = read_regime(reader);
  judgment.relation_name = reader.value();
  judgment.legacy_payload = reader.value();
  judgment.rewrite_direction = static_cast<semantic::RewriteDirection>(reader.number());
  const auto operand_count = reader.number();
  judgment.operands.reserve(operand_count);
  for (std::size_t index = 0; index < operand_count && reader.good(); ++index) judgment.operands.push_back(read_expression(reader));
  const auto condition_count = reader.number();
  judgment.side_conditions.reserve(condition_count);
  for (std::size_t index = 0; index < condition_count && reader.good(); ++index) judgment.side_conditions.push_back(read_constraint(reader));
  judgment.refresh_id();
  return judgment;
}

void write_context(Writer& writer, const semantic::Context& context) {
  writer.value(context.parent_id);
  auto variables = ordered(context.variables, [](const auto& value) { return value.canonical(); });
  writer.number(variables.size());
  for (const auto& variable : variables) {
    writer.value(variable.name);
    write_type_ref(writer, variable.type);
  }
  auto assumptions = ordered(context.assumptions, [](const auto& value) { return value.canonical(); });
  writer.number(assumptions.size());
  for (const auto& assumption : assumptions) {
    writer.value(assumption.predicate);
    writer.boolean(assumption.constraint.has_value());
    if (assumption.constraint) write_constraint(writer, *assumption.constraint);
    writer.value(assumption.legacy_text);
    writer.number(static_cast<std::size_t>(assumption.structure));
  }
  write_regime(writer, context.active_regime);
}

semantic::Context read_context(Reader& reader) {
  semantic::Context context;
  context.parent_id = reader.value();
  const auto variable_count = reader.number();
  context.variables.reserve(variable_count);
  for (std::size_t index = 0; index < variable_count && reader.good(); ++index) {
    semantic::VariableDeclaration variable;
    variable.name = reader.value();
    variable.type = read_type_ref(reader);
    variable.refresh_id();
    context.variables.push_back(std::move(variable));
  }
  const auto assumption_count = reader.number();
  context.assumptions.reserve(assumption_count);
  for (std::size_t index = 0; index < assumption_count && reader.good(); ++index) {
    semantic::Assumption assumption;
    assumption.predicate = reader.value();
    if (reader.boolean()) assumption.constraint = read_constraint(reader);
    assumption.legacy_text = reader.value();
    assumption.structure = static_cast<semantic::MigrationClass>(reader.number());
    assumption.refresh_id();
    context.assumptions.push_back(std::move(assumption));
  }
  context.active_regime = read_regime(reader);
  context.refresh_id();
  return context;
}

void write_theory(Writer& writer, const semantic::Theory& theory) {
  writer.value(theory.version);
  writer.value(theory.provenance);
  writer.number(theory.spaces.size());
  for (const auto& [_, space] : theory.spaces) {
    writer.value(space.id);
    writer.value(space.name);
    writer.number(static_cast<std::size_t>(space.dimension + 1));
    writer.number(static_cast<std::size_t>(space.grade + 1));
    writer.boolean(space.continuous);
    writer.boolean(space.discrete);
    writer.value(space.geometry);
    writer.value(space.regularity);
  }
  writer.number(theory.symbols.size());
  for (const auto& [_, symbol] : theory.symbols) {
    writer.value(symbol.id);
    writer.value(symbol.name);
    write_type_ref(writer, symbol.type);
    writer.boolean(symbol.is_predicate);
  }
  writer.number(theory.operators.size());
  for (const auto& [_, operation] : theory.operators) {
    writer.value(operation.id);
    writer.value(operation.name);
    write_type_ref(writer, operation.domain);
    write_type_ref(writer, operation.codomain);
    write_strings(writer, operation.index_parameters);
    write_strings(writer, operation.parameter_names);
    writer.value(operation.provenance);
  }
  auto facts = ordered(theory.facts, [](const auto& value) { return value.canonical(); });
  writer.number(facts.size());
  for (const auto& fact : facts) write_judgment(writer, fact);
  auto rules = ordered(theory.rewrite_rules, [](const auto& value) { return value.canonical(); });
  writer.number(rules.size());
  for (const auto& rule : rules) {
    write_judgment(writer, rule.judgment);
    writer.number(static_cast<std::size_t>(rule.direction));
    write_provenance(writer, rule.provenance);
  }
}

semantic::Theory read_theory(Reader& reader) {
  semantic::Theory theory;
  theory.version = reader.value();
  theory.provenance = reader.value();
  const auto space_count = reader.number();
  for (std::size_t index = 0; index < space_count && reader.good(); ++index) {
    semantic::SpaceDeclaration space;
    space.id = reader.value();
    space.name = reader.value();
    space.dimension = static_cast<int>(reader.number()) - 1;
    space.grade = static_cast<int>(reader.number()) - 1;
    space.continuous = reader.boolean();
    space.discrete = reader.boolean();
    space.geometry = reader.value();
    space.regularity = reader.value();
    if (space.id.empty()) space.refresh_id();
    theory.add_space(std::move(space));
  }
  const auto symbol_count = reader.number();
  for (std::size_t index = 0; index < symbol_count && reader.good(); ++index) {
    semantic::SymbolDeclaration symbol;
    symbol.id = reader.value();
    symbol.name = reader.value();
    symbol.type = read_type_ref(reader);
    symbol.is_predicate = reader.boolean();
    if (symbol.id.empty()) symbol.refresh_id();
    theory.add_symbol(std::move(symbol));
  }
  const auto operator_count = reader.number();
  for (std::size_t index = 0; index < operator_count && reader.good(); ++index) {
    semantic::OperatorDeclaration operation;
    operation.id = reader.value();
    operation.name = reader.value();
    operation.domain = read_type_ref(reader);
    operation.codomain = read_type_ref(reader);
    operation.index_parameters = read_strings(reader);
    operation.parameter_names = read_strings(reader);
    operation.provenance = reader.value();
    if (operation.id.empty()) operation.refresh_id();
    theory.add_operator(std::move(operation));
  }
  const auto fact_count = reader.number();
  for (std::size_t index = 0; index < fact_count && reader.good(); ++index) theory.add_fact(read_judgment(reader));
  const auto rule_count = reader.number();
  for (std::size_t index = 0; index < rule_count && reader.good(); ++index) {
    semantic::RewriteRule rule;
    rule.judgment = read_judgment(reader);
    rule.direction = static_cast<semantic::RewriteDirection>(reader.number());
    rule.provenance = read_provenance(reader);
    rule.refresh_id();
    theory.rewrite_rules.push_back(std::move(rule));
  }
  theory.refresh_id();
  return theory;
}

void write_obligation(Writer& writer, const semantic::ProofObligation& obligation) {
  writer.value(obligation.label);
  write_judgment(writer, obligation.target);
  write_context(writer, obligation.context);
  write_regime(writer, obligation.regime);
}

semantic::ProofObligation read_obligation(Reader& reader) {
  semantic::ProofObligation obligation;
  obligation.label = reader.value();
  obligation.target = read_judgment(reader);
  obligation.context = read_context(reader);
  obligation.regime = read_regime(reader);
  obligation.refresh_id();
  return obligation;
}

void write_knowledge(Writer& writer, const ResearchKnowledge& knowledge) {
  auto write_judgments = [&](const auto& values) {
    auto sorted = ordered(values, [](const auto& value) { return value.canonical(); });
    writer.number(sorted.size());
    for (const auto& value : sorted) write_judgment(writer, value);
  };
  write_judgments(knowledge.axioms);
  write_judgments(knowledge.trusted_facts);
  write_judgments(knowledge.derived_trusted_facts);
  auto obligations = ordered(knowledge.open_obligations, [](const auto& value) { return value.canonical(); });
  writer.number(obligations.size());
  for (const auto& obligation : obligations) write_obligation(writer, obligation);
  write_judgments(knowledge.unresolved_propositions);
  write_judgments(knowledge.forbidden_assumptions);
}

ResearchKnowledge read_knowledge(Reader& reader) {
  ResearchKnowledge knowledge;
  auto read_judgments = [&](auto& values) {
    const auto count = reader.number();
    values.reserve(count);
    for (std::size_t index = 0; index < count && reader.good(); ++index) values.push_back(read_judgment(reader));
  };
  read_judgments(knowledge.axioms);
  read_judgments(knowledge.trusted_facts);
  read_judgments(knowledge.derived_trusted_facts);
  const auto obligation_count = reader.number();
  knowledge.open_obligations.reserve(obligation_count);
  for (std::size_t index = 0; index < obligation_count && reader.good(); ++index) knowledge.open_obligations.push_back(read_obligation(reader));
  read_judgments(knowledge.unresolved_propositions);
  read_judgments(knowledge.forbidden_assumptions);
  return knowledge;
}

void write_budget(Writer& writer, const ResourceBudget& budget) {
  writer.number(budget.max_transitions);
  writer.number(budget.max_generated_states);
  writer.number(budget.max_active_goals);
  writer.number(budget.max_proof_obligations);
  writer.number(budget.max_verification_requests);
  writer.number(budget.max_strategy_attempts);
  writer.number(budget.max_structural_budget);
  writer.number(budget.max_verification_budget);
  writer.number(budget.max_runtime_ms);
}

ResourceBudget read_budget(Reader& reader) {
  ResourceBudget budget;
  budget.max_transitions = reader.number();
  budget.max_generated_states = reader.number();
  budget.max_active_goals = reader.number();
  budget.max_proof_obligations = reader.number();
  budget.max_verification_requests = reader.number();
  budget.max_strategy_attempts = reader.number();
  budget.max_structural_budget = reader.number();
  budget.max_verification_budget = reader.number();
  budget.max_runtime_ms = reader.number();
  return budget;
}

void write_question(Writer& writer, const ResearchQuestion& question) {
  writer.number(static_cast<std::size_t>(question.kind));
  writer.boolean(question.target_judgment.has_value());
  if (question.target_judgment) write_judgment(writer, *question.target_judgment);
  writer.value(question.subject);
  writer.value(question.relation);
  write_strings(writer, question.requested_objects, false);
}

ResearchQuestion read_question(Reader& reader) {
  ResearchQuestion question;
  question.kind = static_cast<ResearchQuestionKind>(reader.number());
  if (reader.boolean()) question.target_judgment = read_judgment(reader);
  question.subject = reader.value();
  question.relation = reader.value();
  question.requested_objects = read_strings(reader);
  return question;
}

}  // namespace

std::string ResearchProblemCodec::serialize(const ResearchProblem& problem) {
  Writer writer;
  writer.value(problem.relation_contracts.empty() ? "OPFORGE_V3_1_PROBLEM|1|" : "OPFORGE_V3_8R_PROBLEM|1|");
  write_theory(writer, problem.theory);
  write_context(writer, problem.context);
  write_question(writer, problem.question);
  write_strings(writer, problem.scope.theory_slices);
  write_strings(writer, problem.scope.allowed_constructor_families);
  write_strings(writer, problem.scope.bounds);
  write_budget(writer, problem.scope.resources);
  writer.boolean(problem.policy.deterministic);
  writer.boolean(problem.policy.allow_numeric_guidance);
  writer.boolean(problem.policy.allow_runtime_llm);
  writer.boolean(problem.policy.allow_automatic_trust_promotion);
  writer.boolean(problem.policy.allow_unrestricted_linear_combinations);
  writer.value(problem.policy.selection_policy);
  write_knowledge(writer, problem.knowledge);
  writer.value(problem.metadata.problem_id);
  writer.value(problem.metadata.provenance);
  writer.value(problem.metadata.theory_version);
  write_strings(writer, problem.metadata.allowed_constructor_families);
  write_strings(writer, problem.metadata.bounds);
  write_budget(writer, problem.metadata.resources);
  if (!problem.relation_contracts.empty()) write_relation_contracts(writer, problem.relation_contracts);
  return writer.data;
}

ProblemDeserializationResult ResearchProblemCodec::deserialize(const std::string& payload) {
  ProblemDeserializationResult result;
  Reader reader{payload, 0, {}};
  const auto header = reader.value();
  const bool legacy = header == "OPFORGE_V3_1_PROBLEM|1|";
  const bool with_contracts = header == "OPFORGE_V3_8R_PROBLEM|1|";
  if (!legacy && !with_contracts) {
    result.error = "unsupported research problem wire-format version";
    return result;
  }
  ResearchProblem problem;
  problem.theory = read_theory(reader);
  problem.context = read_context(reader);
  problem.question = read_question(reader);
  problem.scope.theory_slices = read_strings(reader);
  problem.scope.allowed_constructor_families = read_strings(reader);
  problem.scope.bounds = read_strings(reader);
  problem.scope.resources = read_budget(reader);
  problem.policy.deterministic = reader.boolean();
  problem.policy.allow_numeric_guidance = reader.boolean();
  problem.policy.allow_runtime_llm = reader.boolean();
  problem.policy.allow_automatic_trust_promotion = reader.boolean();
  problem.policy.allow_unrestricted_linear_combinations = reader.boolean();
  problem.policy.selection_policy = reader.value();
  problem.knowledge = read_knowledge(reader);
  problem.metadata.problem_id = reader.value();
  problem.metadata.provenance = reader.value();
  problem.metadata.theory_version = reader.value();
  problem.metadata.allowed_constructor_families = read_strings(reader);
  problem.metadata.bounds = read_strings(reader);
  problem.metadata.resources = read_budget(reader);
  if (with_contracts) problem.relation_contracts = read_relation_contracts(reader);
  if (!reader.good() || reader.position != payload.size()) {
    result.error = reader.good() ? "trailing bytes in problem payload" : reader.error;
    return result;
  }
  problem.refresh_id();
  result.success = true;
  result.problem = std::move(problem);
  return result;
}

bool ResearchProblemCodec::semantically_equivalent(const ResearchProblem& left, const ResearchProblem& right) {
  return left.canonical() == right.canonical();
}

}  // namespace opforge::research::v3
