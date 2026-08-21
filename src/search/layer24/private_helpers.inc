// Layer 24 private schema, type, and indexing helpers.
namespace {

using Clock = std::chrono::steady_clock;

std::string token(const std::string& value) { return std::to_string(value.size()) + ":" + value; }

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = false) {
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

std::string expression_key(const RichExpressionPtr& expression) {
  return expression ? expression->canonical() : "null";
}

std::string expression_display(const RichExpressionPtr& expression, const rich::RichTheory& theory) {
  if (!expression) return "<null>";
  using Kind = rich::RichExpression::Kind;
  if (expression->kind == Kind::OperatorReference) {
    const auto* operation = theory.semantic_theory.find_operator(expression->reference_id);
    return operation ? operation->name : "op[" + expression->reference_id + "]";
  }
  std::vector<std::string> children;
  for (const auto& child : expression->children) children.push_back(expression_display(child, theory));
  const auto join = [&]() {
    std::string value;
    for (std::size_t i = 0; i < children.size(); ++i) {
      if (i) value += ",";
      value += children[i];
    }
    return value;
  };
  if (expression->kind == Kind::Composition) return "Compose(" + join() + ")";
  if (expression->kind == Kind::Product) return (expression->reference_id.empty() ? "Product" : expression->reference_id) + "(" + join() + ")";
  if (expression->kind == Kind::Restriction) return "Restrict(" + join() + "," + expression->reference_id + ")";
  if (expression->kind == Kind::Tensor) return "Tensor(" + join() + ")";
  if (expression->kind == Kind::DualMap) return "Dual(" + join() + ")";
  if (expression->kind == Kind::Adjoint) return "Adjoint(" + join() + ")";
  if (expression->kind == Kind::ScalarCombination) return "Scalar(" + expression->scalar + "," + join() + ")";
  return expression_key(expression);
}

std::string rich_status(const RichStatus value) { return rich::to_string(value); }

std::string family_name(const rich::RichConstructorFamily family) { return rich::to_string(family); }

std::string decode_type_name(std::string value) {
  for (int depth = 0; depth < 4 && value.rfind("type[", 0) == 0; ++depth) {
    const auto colon = value.find(':', 5);
    if (colon == std::string::npos) break;
    std::size_t length = 0;
    try {
      length = static_cast<std::size_t>(std::stoul(value.substr(5, colon - 5)));
    } catch (...) {
      break;
    }
    const auto start = colon + 1;
    if (start + length > value.size()) break;
    value = value.substr(start, length);
  }
  return value;
}

std::string endpoint(const TypeRef& type, std::size_t which) {
  if (type.constructor != "Operator" || type.arguments.size() != 2 || which > 1) return {};
  return decode_type_name(type.arguments[which].value);
}

TypeRef operator_type(const std::string& domain, const std::string& codomain) {
  return TypeRef::operator_type(TypeRef::named(domain), TypeRef::named(codomain));
}

std::string target_constraint(const rich::RichProblem& goal, const std::string& key) {
  for (const auto& constraint : goal.constraints)
    if (constraint.key == key) return constraint.value;
  return {};
}

std::vector<std::string> target_constraints(const rich::RichProblem& goal, const std::string& key) {
  std::vector<std::string> result;
  for (const auto& constraint : goal.constraints)
    if (constraint.key == key) result.push_back(constraint.value);
  return result;
}

bool has_value(const std::vector<std::string>& values, const std::string& value) {
  return std::find(values.begin(), values.end(), value) != values.end();
}

bool is_trusted(const rich::RichFactKind kind) {
  return kind == rich::RichFactKind::DeclaredPropertyFact || kind == rich::RichFactKind::DerivedProperty;
}

bool type_equal(const RichTypeResult& result, const TypeRef& target) {
  return result.status == RichStatus::Satisfied && !target.is_unknown() && result.type == target;
}

bool target_endomorphism(const TypeRef& target, std::string* space = nullptr) {
  const auto domain = endpoint(target, 0);
  const auto codomain = endpoint(target, 1);
  if (domain.empty() || domain != codomain) return false;
  if (space) *space = domain;
  return true;
}

bool form_matches(const RichExpressionPtr& expression, const std::string& form) {
  if (!expression) return false;
  if (form.empty()) return true;
  using Kind = rich::RichExpression::Kind;
  if (form == "primitive") return expression->kind == Kind::OperatorReference;
  if (form == "composition" || form == "indexed_composition") return expression->kind == Kind::Composition;
  if (form == "commutator") return expression->kind == Kind::Product && expression->reference_id == "commutator";
  if (form == "conjugation") return expression->kind == Kind::Product && expression->reference_id == "conjugation";
  if (form == "restriction") return expression->kind == Kind::Restriction;
  if (form == "tensor") return expression->kind == Kind::Tensor;
  if (form == "dual_map") return expression->kind == Kind::DualMap;
  if (form == "adjoint") return expression->kind == Kind::Adjoint;
  if (form == "product") return expression->kind == Kind::Product;
  return false;
}

bool schema_has_form(const Layer24Schema& schema, const std::vector<std::string>& forms) {
  if (forms.empty()) return true;
  return std::any_of(forms.begin(), forms.end(), [&](const auto& form) {
    return std::find(schema.output_forms.begin(), schema.output_forms.end(), form) != schema.output_forms.end();
  });
}

bool schema_can_produce_property(const Layer24Schema& schema, const std::string& property) {
  if (property.empty()) return true;
  if (std::find(schema.guaranteed_properties.begin(), schema.guaranteed_properties.end(), property) !=
      schema.guaranteed_properties.end()) return true;
  // These two are rule conclusions whose premises are checked incrementally.
  if ((property == "linear" || property == "invertible") &&
      (schema.family == rich::RichConstructorFamily::Composition ||
       schema.family == rich::RichConstructorFamily::Tensor)) return true;
  if (property == "invertible" && schema.output_forms.end() !=
      std::find(schema.output_forms.begin(), schema.output_forms.end(), "conjugation")) return true;
  return schema.family == rich::RichConstructorFamily::Restriction && property == "linear";
}

std::vector<Layer24Schema> default_schemas() {
  std::vector<Layer24Schema> schemas;
  auto add = [&](const char* id, const char* name, rich::RichConstructorFamily family, std::size_t arity,
                 std::vector<std::string> forms, std::vector<std::string> properties = {}) {
    Layer24Schema schema;
    schema.id = id;
    schema.name = name;
    schema.family = family;
    schema.arity = arity;
    schema.output_forms = std::move(forms);
    schema.guaranteed_properties = std::move(properties);
    schema.refresh_id();
    schemas.push_back(std::move(schema));
  };
  add("layer24.primitive", "indexed primitive retrieval", rich::RichConstructorFamily::Composition, 1, {"primitive"});
  add("layer24.composition", "typed composition", rich::RichConstructorFamily::Composition, 2,
      {"composition"}, {"linear", "invertible"});
  add("layer24.indexed-composition", "indexed adjacent composition", rich::RichConstructorFamily::Composition, 2,
      {"indexed_composition"}, {"linear"});
  add("layer24.commutator", "commutator form", rich::RichConstructorFamily::ProductSpace, 2, {"commutator"});
  add("layer24.conjugation", "conjugation form", rich::RichConstructorFamily::ProductSpace, 2, {"conjugation"});
  add("layer24.restriction", "restriction from inclusion", rich::RichConstructorFamily::Restriction, 1,
      {"restriction"}, {"linear"});
  add("layer24.tensor", "tensor operator", rich::RichConstructorFamily::Tensor, 2, {"tensor"}, {"linear"});
  add("layer24.dual-map", "dual map", rich::RichConstructorFamily::DualMap, 1, {"dual_map"});
  add("layer24.adjoint", "adjoint form", rich::RichConstructorFamily::Adjoint, 1, {"adjoint"});
  add("layer24.product", "product space form", rich::RichConstructorFamily::ProductSpace, 2, {"product"});
  return schemas;
}

std::vector<Layer24Schema> schemas_or_default(const Layer24Problem& problem) {
  return problem.schemas.empty() ? default_schemas() : problem.schemas;
}

struct Node {
  RichExpressionPtr expression;
  RichTypeResult type;
  std::size_t depth{0};
  std::size_t cost{0};
};

std::string node_type_key(const Node& node, const rich::RichTheory& theory, const Context& context,
                          const ValidityRegime& regime) {
  (void)theory;
  return rich_status(node.type.status) + "|" + node.type.type.canonical() + "|" + context.canonical() + "|" + regime.canonical();
}

bool node_endpoint_matches(const RichTypeResult& type, const std::string& domain, const std::string& codomain) {
  return type.status == RichStatus::Satisfied && endpoint(type.type, 0) == domain && endpoint(type.type, 1) == codomain;
}

std::string pair_key(const std::string& domain, const std::string& codomain) { return domain + "|" + codomain; }

std::string form_for_schema(const Layer24Schema& schema) {
  return schema.output_forms.empty() ? "" : schema.output_forms.front();
}

void sort_unique(std::vector<std::string>& values) {
  std::sort(values.begin(), values.end());
  values.erase(std::unique(values.begin(), values.end()), values.end());
}

void sort_unique_ids(std::vector<SemanticId>& values) {
  std::sort(values.begin(), values.end());
  values.erase(std::unique(values.begin(), values.end()), values.end());
}

std::string candidate_key(const Layer24Candidate& candidate, const Layer24Problem& problem) {
  return list("layer24.quotient", {expression_key(candidate.expression), candidate.type.type.canonical(),
                                   rich_status(candidate.type.status), problem.goal.context.canonical(), problem.goal.regime.canonical(),
                                   problem.equivalence_theory_id});
}

bool required_form_satisfied(const rich::RichProblem& goal, const RichExpressionPtr& expression) {
  const auto forms = target_constraints(goal, "constructor_form");
  return forms.empty() || std::any_of(forms.begin(), forms.end(), [&](const auto& form) { return form_matches(expression, form); });
}

bool schema_form_satisfied(const rich::RichProblem& goal, const Layer24Schema& schema) {
  return schema_has_form(schema, target_constraints(goal, "constructor_form"));
}

std::vector<std::string> required_properties(const rich::RichProblem& goal) {
  return target_constraints(goal, "property");
}

std::vector<std::string> required_forms(const rich::RichProblem& goal) {
  return target_constraints(goal, "constructor_form");
}

std::string cache_type_key(const std::string& theory_digest, const Context& context, const ValidityRegime& regime,
                           const RichExpressionPtr& expression) {
  return list("type-cache", {theory_digest, context.id, context.canonical(),
                              regime.id, regime.canonical(), expression_key(expression)});
}

std::string cache_property_key(const std::string& theory_digest, const Context& context, const ValidityRegime& regime,
                               const RichExpressionPtr& expression, const std::string& property) {
  return list("property-cache", {theory_digest, context.id, context.canonical(),
                                  regime.id, regime.canonical(), property, expression_key(expression)});
}

std::string cache_applicability_key(const std::string& theory_digest, const Layer24Schema& schema,
                                    const rich::RichProblem& goal, const std::vector<std::string>& child_keys) {
  return list("applicability-cache", {theory_digest, schema.canonical(),
                                       goal.canonical(), list("children", child_keys, true)});
}

struct Evaluation {
  RichTypeResult type;
  RichStatus property{RichStatus::Satisfied};
  std::vector<rich::RichProofObligation> obligations;
};

rich::RichExpressionPtr make_expression(const Layer24Schema& schema, const std::vector<RichExpressionPtr>& children,
                                        const rich::RichProblem& goal) {
  using Family = rich::RichConstructorFamily;
  if (schema.id == "layer24.primitive") return children.empty() ? nullptr : children.front();
  if (schema.family == Family::Composition) {
    if (children.size() != 2) return nullptr;
    return rich::RichExpression::composition(children[0], children[1]);
  }
  if (schema.family == Family::ProductSpace) {
    if (children.size() != 2) return nullptr;
    const auto form = form_for_schema(schema);
    rich::RichExpression expression;
    expression.kind = rich::RichExpression::Kind::Product;
    expression.reference_id = form == "conjugation" ? "conjugation" : form == "commutator" ? "commutator" : "product";
    expression.children = {children[0], children[1]};
    return std::make_shared<const rich::RichExpression>(std::move(expression));
  }
  if (schema.family == Family::Restriction && children.size() == 1)
    return rich::RichExpression::restriction(children.front(), target_constraint(goal, "subspace"));
  if (schema.family == Family::Tensor && children.size() == 2) return rich::RichExpression::tensor(children[0], children[1]);
  if (schema.family == Family::DualMap && children.size() == 1) return rich::RichExpression::dual_map(children.front());
  if (schema.family == Family::Adjoint && children.size() == 1) return rich::RichExpression::adjoint(children.front());
  return nullptr;
}

bool pair_is_index_adjacent(const rich::RichTheory& theory, const RichExpressionPtr& left, const RichExpressionPtr& right) {
  if (!left || !right || left->kind != rich::RichExpression::Kind::OperatorReference ||
      right->kind != rich::RichExpression::Kind::OperatorReference) return false;
  const auto* outer = theory.semantic_theory.find_operator(left->reference_id);
  const auto* inner = theory.semantic_theory.find_operator(right->reference_id);
  if (!outer || !inner || outer->index_parameters.empty() || inner->index_parameters.empty()) return false;
  return outer->index_parameters.size() == 1 && inner->index_parameters.size() == 1 &&
         outer->index_parameters.front().find("+1") != std::string::npos &&
         inner->index_parameters.front().find("+1") == std::string::npos;
}

bool family_goal_match(const Layer24Schema& schema, const rich::RichProblem& goal) {
  const auto forms = required_forms(goal);
  if (forms.empty()) return true;
  return schema_has_form(schema, forms);
}

}  // namespace
