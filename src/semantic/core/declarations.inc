IndexTerm IndexTerm::literal(std::string value) { return {Kind::Literal, std::move(value), 0}; }
IndexTerm IndexTerm::variable(std::string name, int offset) { return {Kind::Variable, std::move(name), offset}; }
std::string IndexTerm::canonical() const {
  return list("index", {kind == Kind::Literal ? "literal" : "variable", value, std::to_string(offset)});
}
bool IndexTerm::operator==(const IndexTerm& other) const {
  return kind == other.kind && value == other.value && offset == other.offset;
}

TypeArgument TypeArgument::literal(std::string value) { return {Kind::Literal, std::move(value), 0}; }
TypeArgument TypeArgument::index(std::string variable, int offset) { return {Kind::Index, std::move(variable), offset}; }
std::string TypeArgument::canonical() const {
  return list("type_arg", {kind == Kind::Literal ? "literal" : "index", value, std::to_string(offset)});
}
bool TypeArgument::operator==(const TypeArgument& other) const {
  return kind == other.kind && value == other.value && offset == other.offset;
}

TypeRef TypeRef::unknown() { return {}; }
TypeRef TypeRef::named(std::string name) { return {std::move(name), {}}; }
TypeRef TypeRef::indexed(std::string constructor, std::vector<TypeArgument> arguments) {
  return {std::move(constructor), std::move(arguments)};
}
TypeRef TypeRef::operator_type(const TypeRef& domain, const TypeRef& codomain) {
  return indexed("Operator", {TypeArgument::literal(domain.canonical()), TypeArgument::literal(codomain.canonical())});
}
bool TypeRef::is_unknown() const { return constructor.empty(); }
std::string TypeRef::canonical() const {
  if (is_unknown()) return "type:unknown";
  std::vector<std::string> args;
  for (const auto& argument : arguments) args.push_back(argument.canonical());
  return list("type", {constructor, list("args", args)});
}
bool TypeRef::operator==(const TypeRef& other) const { return canonical() == other.canonical(); }

std::string ParameterValue::canonical() const { return list("parameter", {name, value}); }

void SpaceDeclaration::refresh_id() { id = deterministic_id("space", canonical()); }
std::string SpaceDeclaration::canonical() const {
  return list("space", {name, std::to_string(dimension), std::to_string(grade), continuous ? "continuous" : "not_continuous",
                         discrete ? "discrete" : "not_discrete", geometry, regularity});
}

void SymbolDeclaration::refresh_id() { id = deterministic_id("symbol", canonical()); }
std::string SymbolDeclaration::canonical() const {
  return list("symbol", {name, type.canonical(), is_predicate ? "predicate" : "term"});
}

void OperatorDeclaration::refresh_id() { id = deterministic_id("operator", canonical()); }
std::string OperatorDeclaration::canonical() const {
  return list("operator", {name, domain.canonical(), codomain.canonical(), list("indices", index_parameters),
                            list("parameters", parameter_names), provenance});
}

void VariableDeclaration::refresh_id() { id = deterministic_id("variable", canonical()); }
std::string VariableDeclaration::canonical() const { return list("variable", {name, type.canonical()}); }

std::string Constraint::canonical() const {
  return list("constraint", {to_string(kind), to_string(relation), key, value});
}
bool Constraint::operator==(const Constraint& other) const { return canonical() == other.canonical(); }

void ValidityRegime::refresh_id() { id = deterministic_id("regime", canonical()); }
std::string ValidityRegime::canonical() const {
  return list("regime", canonical_values(constraints, [](const auto& constraint) { return constraint.canonical(); }));
}
bool ValidityRegime::contains(const Constraint& constraint) const {
  return std::any_of(constraints.begin(), constraints.end(), [&](const auto& item) { return item == constraint; });
}
RegimeCompatibility ValidityRegime::compare(const ValidityRegime& other) const {
  if (canonical() == other.canonical()) return RegimeCompatibility::Equal;
  bool unknown = false;
  for (const auto& left : constraints) {
    for (const auto& right : other.constraints) {
      if (left.kind != right.kind || left.key != right.key) continue;
      if (left == right) continue;
      if (left.relation == ConstraintRelation::Equals && right.relation == ConstraintRelation::Equals) return RegimeCompatibility::Incompatible;
      if (left.relation == ConstraintRelation::Equals && right.relation == ConstraintRelation::NotEquals && left.value == right.value)
        return RegimeCompatibility::Incompatible;
      if (right.relation == ConstraintRelation::Equals && left.relation == ConstraintRelation::NotEquals && left.value == right.value)
        return RegimeCompatibility::Incompatible;
      unknown = true;
    }
  }
  return unknown ? RegimeCompatibility::Unknown : RegimeCompatibility::Compatible;
}

void Assumption::refresh_id() { id = deterministic_id("assumption", canonical()); }
std::string Assumption::canonical() const {
  return list("assumption", {predicate, constraint ? constraint->canonical() : "none", legacy_text, to_string(structure)});
}

std::string ProvenanceEntry::canonical() const { return list("provenance_entry", {source_id, source_kind, version, detail}); }
std::string Provenance::canonical() const {
  return list("provenance", canonical_values(entries, [](const auto& entry) { return entry.canonical(); }));
}

void Evidence::refresh_id() { id = deterministic_id("evidence", canonical()); }
std::string Evidence::canonical() const { return list("evidence", {type, checker, version, result}); }

ExpressionPtr make_expression(Expression expression) {
  expression.id = deterministic_id("expression", expression.canonical());
  return std::make_shared<const Expression>(std::move(expression));
}

ExpressionPtr Expression::variable(const SemanticId& id, const TypeRef& type) {
  Expression expression; expression.kind = ExpressionKind::VariableReference; expression.reference_id = id; expression.declared_type = type; return make_expression(std::move(expression));
}
ExpressionPtr Expression::symbol(const SemanticId& id, const TypeRef& type) {
  Expression expression; expression.kind = ExpressionKind::SymbolReference; expression.reference_id = id; expression.declared_type = type; return make_expression(std::move(expression));
}
ExpressionPtr Expression::operator_reference(const SemanticId& id) {
  Expression expression; expression.kind = ExpressionKind::OperatorReference; expression.reference_id = id; return make_expression(std::move(expression));
}
ExpressionPtr Expression::indexed_operator_reference(const SemanticId& id, std::vector<IndexTerm> indices) {
  Expression expression; expression.kind = ExpressionKind::IndexedOperatorReference; expression.reference_id = id; expression.indices = std::move(indices); return make_expression(std::move(expression));
}
ExpressionPtr Expression::parameterized_operator_reference(const SemanticId& id, std::vector<ParameterValue> parameters) {
  Expression expression; expression.kind = ExpressionKind::ParameterizedOperatorReference; expression.reference_id = id; expression.parameters = std::move(parameters); return make_expression(std::move(expression));
}
ExpressionPtr Expression::operator_application(ExpressionPtr operation, ExpressionPtr argument) {
  Expression expression; expression.kind = ExpressionKind::OperatorApplication; expression.children = {std::move(operation), std::move(argument)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::composition(ExpressionPtr outer, ExpressionPtr inner) {
  Expression expression; expression.kind = ExpressionKind::Composition; expression.children = {std::move(outer), std::move(inner)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::addition(ExpressionPtr left, ExpressionPtr right) {
  Expression expression; expression.kind = ExpressionKind::Addition; expression.children = {std::move(left), std::move(right)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::scalar_multiplication(std::string scalar, ExpressionPtr child) {
  Expression expression; expression.kind = ExpressionKind::ScalarMultiplication; expression.literal_value = std::move(scalar); expression.children = {std::move(child)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::direct_sum(ExpressionPtr left, ExpressionPtr right) {
  Expression expression; expression.kind = ExpressionKind::DirectSum; expression.children = {std::move(left), std::move(right)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::adjoint(ExpressionPtr child) {
  Expression expression; expression.kind = ExpressionKind::Adjoint; expression.children = {std::move(child)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::inverse_candidate(ExpressionPtr child, std::string inverse_kind) {
  Expression expression; expression.kind = ExpressionKind::InverseCandidate;
  expression.literal_value = std::move(inverse_kind); expression.children = {std::move(child)};
  return make_expression(std::move(expression));
}
ExpressionPtr Expression::commutator(ExpressionPtr left, ExpressionPtr right) {
  Expression expression; expression.kind = ExpressionKind::Commutator;
  expression.children = {std::move(left), std::move(right)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::conjugation(ExpressionPtr transform, ExpressionPtr child) {
  Expression expression; expression.kind = ExpressionKind::Conjugation;
  expression.children = {std::move(transform), std::move(child)}; return make_expression(std::move(expression));
}
ExpressionPtr Expression::literal(std::string value, const TypeRef& type) {
  Expression expression; expression.kind = ExpressionKind::Literal; expression.literal_value = std::move(value); expression.declared_type = type; return make_expression(std::move(expression));
}
ExpressionPtr Expression::zero(const TypeRef& type) {
  Expression expression; expression.kind = ExpressionKind::Zero; expression.declared_type = type; return make_expression(std::move(expression));
}
ExpressionPtr Expression::identity(const TypeRef& type) {
  Expression expression; expression.kind = ExpressionKind::Identity; expression.declared_type = type; return make_expression(std::move(expression));
}
std::string Expression::canonical() const {
  std::vector<std::string> child_values;
  for (const auto& child : children) child_values.push_back(child ? child->canonical() : "null");
  const auto index_values = canonical_values(indices, [](const auto& index) { return index.canonical(); }, false);
  const auto parameter_values = canonical_values(parameters, [](const auto& parameter) { return parameter.canonical(); });
  return list("expression", {to_string(kind), reference_id, literal_value, declared_type.canonical(),
                              list("indices", index_values), list("parameters", parameter_values),
                              list("children", child_values, false)});
}

void Context::refresh_id() { id = deterministic_id("context", canonical()); }
std::string Context::canonical() const {
  const auto variable_values = canonical_values(variables, [](const auto& variable) { return variable.canonical(); });
  const auto assumption_values = canonical_values(assumptions, [](const auto& assumption) { return assumption.canonical(); });
  return list("context", {parent_id, list("variables", variable_values), list("assumptions", assumption_values), active_regime.canonical()});
}
const VariableDeclaration* Context::find_variable(const SemanticId& variable_id) const {
  const auto found = std::find_if(variables.begin(), variables.end(), [&](const auto& variable) { return variable.id == variable_id; });
  return found == variables.end() ? nullptr : &*found;
}
RegimeCompatibility Context::satisfies(const std::vector<Constraint>& required) const {
  if (required.empty()) return RegimeCompatibility::Compatible;
  ValidityRegime requirement; requirement.constraints = required; requirement.refresh_id();
  if (active_regime.compare(requirement) == RegimeCompatibility::Incompatible)
    return RegimeCompatibility::Incompatible;
  bool all_assumed = true;
  for (const auto& constraint : required) {
    const bool found = active_regime.contains(constraint) || std::any_of(assumptions.begin(), assumptions.end(), [&](const auto& assumption) {
      return assumption.constraint && *assumption.constraint == constraint;
    });
    all_assumed &= found;
  }
  return all_assumed ? RegimeCompatibility::Compatible : RegimeCompatibility::Unknown;
}

void Judgment::refresh_id() { id = deterministic_id("judgment", canonical()); }
std::string Judgment::canonical() const {
  std::vector<std::string> operand_values;
  for (const auto& operand : operands) operand_values.push_back(operand ? operand->canonical() : "null");
  if (kind == JudgmentKind::Equality || kind == JudgmentKind::Equivalence) std::sort(operand_values.begin(), operand_values.end());
  const auto side_values = canonical_values(side_conditions, [](const auto& condition) { return condition.canonical(); });
  return list("judgment", {to_string(kind), context_id, regime.canonical(), relation_name, legacy_payload,
                            to_string(rewrite_direction), list("operands", operand_values, false),
                            list("side_conditions", side_values)});
}

void ProofObligation::refresh_id() { id = deterministic_id("proof_obligation", canonical()); }
std::string ProofObligation::canonical() const {
  if (missing_premise.has_value()) {
    return list("proof_obligation", {label, target.canonical(), context.canonical(), regime.canonical(),
                                      missing_premise->canonical()});
  }
  return list("proof_obligation", {label, target.canonical(), context.canonical(), regime.canonical()});
}

void ProofState::refresh_id() { id = deterministic_id("proof_state", canonical()); }
std::string ProofState::canonical() const {
  const auto obligation_values = canonical_values(obligations, [](const auto& obligation) {
    return list("obligation_state", {obligation.canonical(), to_string(obligation.status), obligation.reason});
  });
  return list("proof_state", {target.canonical(), list("obligations", obligation_values), provenance.canonical()});
}

void RewriteRule::refresh_id() { id = deterministic_id("rewrite_rule", canonical()); }
std::string RewriteRule::canonical() const {
  return list("rewrite_rule", {judgment.canonical(), to_string(direction), provenance.canonical()});
}

void Theory::refresh_id() { id = deterministic_id("theory", canonical()); }
std::string Theory::canonical() const {
  std::vector<std::string> space_values, symbol_values, operator_values, fact_values, rewrite_values;
  for (const auto& [_, space] : spaces) space_values.push_back(space.canonical());
  for (const auto& [_, symbol] : symbols) symbol_values.push_back(symbol.canonical());
  for (const auto& [_, op] : operators) operator_values.push_back(op.canonical());
  for (const auto& fact : facts) fact_values.push_back(fact.canonical());
  for (const auto& rule : rewrite_rules) rewrite_values.push_back(rule.canonical());
  std::sort(fact_values.begin(), fact_values.end());
  std::sort(rewrite_values.begin(), rewrite_values.end());
  return list("theory", {version, provenance, list("spaces", space_values), list("symbols", symbol_values),
                          list("operators", operator_values), list("facts", fact_values), list("rewrite_rules", rewrite_values)});
}
bool Theory::add_space(SpaceDeclaration space) {
  if (space.id.empty()) space.refresh_id();
  return spaces.emplace(space.id, std::move(space)).second;
}
bool Theory::add_symbol(SymbolDeclaration symbol) {
  if (symbol.id.empty()) symbol.refresh_id();
  return symbols.emplace(symbol.id, std::move(symbol)).second;
}
bool Theory::add_operator(OperatorDeclaration op) {
  if (op.id.empty()) op.refresh_id();
  return operators.emplace(op.id, std::move(op)).second;
}
void Theory::add_fact(Judgment fact) {
  if (fact.id.empty()) fact.refresh_id();
  facts.push_back(std::move(fact));
}
bool Theory::add_rewrite_rule(RewriteRule rule, const Context& context, std::string* reason) {
  if (rule.judgment.rewrite_direction == RewriteDirection::None)
    rule.judgment.rewrite_direction = rule.direction;
  const auto safety = rewrite_safety(rule.judgment, *this, context);
  if (safety.safety != RewriteSafety::Allowed) {
    if (reason) *reason = safety.reason;
    return false;
  }
  if (rule.direction == RewriteDirection::None) rule.direction = rule.judgment.rewrite_direction;
  if (rule.id.empty()) rule.refresh_id();
  rewrite_rules.push_back(std::move(rule));
  return true;
}
const SpaceDeclaration* Theory::find_space(const SemanticId& value) const {
  const auto found = spaces.find(value); return found == spaces.end() ? nullptr : &found->second;
}
const SymbolDeclaration* Theory::find_symbol(const SemanticId& value) const {
  const auto found = symbols.find(value); return found == symbols.end() ? nullptr : &found->second;
}
const OperatorDeclaration* Theory::find_operator(const SemanticId& value) const {
  const auto found = operators.find(value); return found == operators.end() ? nullptr : &found->second;
}
