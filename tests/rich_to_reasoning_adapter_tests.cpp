#include "opforge/semantic/rich_to_reasoning.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using opforge::rich::RichExpression;
using opforge::rich::RichExpressionPtr;
using opforge::rich::RichProblem;
using opforge::rich::RichSpace;
using opforge::rich::RichTheory;
using opforge::rich::SpaceProperty;
using opforge::semantic::Expression;
using opforge::semantic::TypeRef;

struct Fixture {
  RichTheory theory;
  RichProblem problem;
  opforge::semantic::Judgment target;
  opforge::reasoning::GoalSearchScope scope;
};

void require(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}

RichSpace space(const std::string& id, bool indexed) {
  RichSpace result;
  result.id = id;
  result.name = id;
  result.properties.insert(SpaceProperty::VectorSpace);
  if (indexed) result.properties.insert(SpaceProperty::IndexedSpace);
  result.explicitly_declared = true;
  result.refresh_id();
  return result;
}

Fixture make_chain(std::size_t depth, bool indexed = false, bool with_composite_visible = true) {
  Fixture result;
  result.theory.semantic_theory.version = "generic-bridge-fixture-v1";
  result.theory.semantic_theory.provenance = "generic-fixture";
  std::vector<std::string> spaces;
  for (std::size_t index = 0; index <= depth; ++index) {
    spaces.push_back("space_" + std::to_string(index));
    result.theory.add_space(space(spaces.back(), indexed));
  }
  std::vector<RichExpressionPtr> primitives;
  for (std::size_t index = 0; index < depth; ++index) {
    opforge::semantic::OperatorDeclaration declaration;
    declaration.id = "op_" + std::to_string(index);
    declaration.name = "primitive";
    declaration.domain = TypeRef::named(spaces[index]);
    declaration.codomain = TypeRef::named(spaces[index + 1]);
    if (indexed) {
      declaration.index_parameters = {"i"};
      declaration.parameter_names = {"i"};
    }
    declaration.provenance = "generic-fixture";
    result.theory.semantic_theory.add_operator(std::move(declaration));
    primitives.push_back(RichExpression::operator_reference("op_" + std::to_string(index)));
  }
  result.theory.semantic_theory.refresh_id();
  result.theory.refresh_metrics();
  result.theory.refresh_id();

  const auto target_type = TypeRef::operator_type(TypeRef::named(spaces.front()), TypeRef::named(spaces.back()));
  result.problem.target_type = target_type;
  result.problem.visible_operands = primitives;
  if (with_composite_visible) {
    RichExpressionPtr composite = primitives.front();
    for (std::size_t index = 1; index < primitives.size(); ++index)
      composite = RichExpression::composition(primitives[index], composite);
    result.problem.visible_operands = {composite};
  }
  result.problem.context.active_regime.constraints.push_back({
      opforge::semantic::ConstraintKind::Structure,
      opforge::semantic::ConstraintRelation::Equals,
      "typed_chain",
      "true"});
  result.problem.context.active_regime.refresh_id();
  opforge::semantic::VariableDeclaration variable;
  variable.id = "goal";
  variable.name = "goal";
  variable.type = target_type;
  result.problem.context.variables.push_back(variable);
  result.problem.context.refresh_id();
  result.problem.regime = result.problem.context.active_regime;

  result.target.kind = opforge::semantic::JudgmentKind::Definedness;
  result.target.context_id = result.problem.context.id;
  result.target.regime = result.problem.regime;
  result.target.relation_name = "definedness";
  result.target.status = opforge::semantic::EpistemicStatus::StructuralCandidate;
  result.target.operands = {Expression::variable("goal", target_type)};
  result.target.refresh_id();

  result.scope.quotient_scope.theory_id = result.theory.semantic_theory.id;
  result.scope.quotient_scope.theory_version = result.theory.semantic_theory.version;
  result.scope.quotient_scope.grammar_id = "generic-bridge-grammar-v1";
  result.scope.quotient_scope.allowed_construction_kinds = {"constructor", "composition", "indexed"};
  result.scope.quotient_scope.max_depth = depth;
  result.scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  result.scope.quotient_scope.context_id = result.problem.context.id;
  result.scope.quotient_scope.regime = result.problem.regime;
  result.scope.quotient_scope.deterministic_seed = 2121;
  result.scope.forward_grammar_id = "generic-bridge-grammar-v1";
  result.scope.backward_rule_set_id = "generic-bridge-rules-v1";
  result.scope.max_forward_depth = depth;
  result.scope.max_backward_depth = depth;
  result.scope.deterministic_seed = 2121;
  result.scope.refresh_id();
  return result;
}

opforge::rich::TranslationResult translate(const Fixture& fixture) {
  return opforge::rich::RichToReasoningAdapter{}.translate({
      fixture.theory, fixture.problem, fixture.target, fixture.scope});
}

void test_depths() {
  for (const std::size_t depth : {2U, 3U, 4U, 5U}) {
    const auto result = translate(make_chain(depth));
    require(result.executable(), "depth translation failed at " + std::to_string(depth) + ": " + result.reason);
    require(result.problem.theory.operators.size() == depth, "operator graph changed at depth " + std::to_string(depth));
    require(result.problem.scope.quotient_scope.max_depth == depth, "depth scope changed");
    require(result.translated_visible_operands == 1, "composite visible operand was not translated");
    require(result.problem.forward_seed_constructions.size() == 1, "visible operand seed was not preserved");
  }
}

void test_indexed_chain() {
  const auto fixture = make_chain(3, true);
  const auto result = translate(fixture);
  require(result.executable(), "indexed typed chain was rejected");
  require(result.problem.theory.operators.at("op_0").index_parameters == std::vector<std::string>{"i"},
          "operator index parameter was dropped");
  require(result.problem.theory.operators.at("op_0").parameter_names == std::vector<std::string>{"i"},
          "operator parameter name was dropped");
}

void test_unsupported_and_unknown() {
  auto fixture = make_chain(2, false, false);
  fixture.problem.visible_operands = {RichExpression::tensor(
      RichExpression::operator_reference("op_0"), RichExpression::operator_reference("op_1"))};
  const auto unsupported = translate(fixture);
  require(unsupported.status == opforge::rich::TranslationStatus::Unsupported,
          "unrepresentable Rich tensor did not stay unsupported");

  fixture = make_chain(2);
  fixture.target.context_id = "other-context";
  const auto unknown = translate(fixture);
  require(unknown.status == opforge::rich::TranslationStatus::Unsupported,
          "context mismatch was not rejected conservatively");
}

void test_context_regime_and_determinism() {
  const auto fixture = make_chain(4);
  const auto first = translate(fixture);
  const auto second = translate(fixture);
  const auto third = translate(fixture);
  require(first.executable(), "context/regime fixture did not translate");
  require(first.problem.context.canonical() == fixture.problem.context.canonical(), "context was not preserved");
  require(first.problem.context.active_regime.canonical() == fixture.problem.regime.canonical(),
          "validity regime was not preserved");
  require(first.problem.target.kind == fixture.target.kind, "target judgment kind changed");
  require(first.problem.target.operands.front()->canonical() == fixture.target.operands.front()->canonical(),
          "target operand changed");
  require(first.canonical() == second.canonical() && second.canonical() == third.canonical(),
          "translation is not deterministic across three runs");
}

void test_historical_v21_equivalence() {
  const auto fixture = make_chain(3);
  const auto translated = translate(fixture);
  require(translated.executable(), "historical equivalence fixture did not translate");

  opforge::reasoning::Problem historical;
  historical.theory = fixture.theory.semantic_theory;
  historical.context = fixture.problem.context;
  historical.target = fixture.target;
  historical.scope = fixture.scope;
  historical.scope.quotient_scope.theory_id = historical.theory.id;
  historical.scope.refresh_id();

  require(translated.problem.theory.operators.size() == historical.theory.operators.size(),
          "translated operator graph size differs from historical V2.1 graph");
  for (const auto& [id, declaration] : historical.theory.operators) {
    require(translated.problem.theory.operators.at(id).canonical() == declaration.canonical(),
            "translated operator graph differs from historical V2.1 graph");
  }
  require(translated.problem.context.canonical() == historical.context.canonical(),
          "translated context differs from historical V2.1 problem");
  require(translated.problem.target.kind == historical.target.kind &&
              translated.problem.target.operands.front()->canonical() == historical.target.operands.front()->canonical(),
          "translated endpoint target differs from historical V2.1 problem");
  require(translated.problem.scope.forward_grammar_id == historical.scope.forward_grammar_id &&
              translated.problem.scope.backward_rule_set_id == historical.scope.backward_rule_set_id &&
              translated.problem.scope.max_forward_depth == historical.scope.max_forward_depth &&
              translated.problem.scope.max_backward_depth == historical.scope.max_backward_depth,
          "translated grammar assumptions differ from historical V2.1 problem");
}

}  // namespace

int main() {
  try {
    test_depths();
    test_indexed_chain();
    test_unsupported_and_unknown();
    test_context_regime_and_determinism();
    test_historical_v21_equivalence();
    std::cout << "RICH_TO_REASONING_ADAPTER_TESTS_PASS version="
              << opforge::rich::rich_to_reasoning_adapter_version()
              << " digest=" << opforge::rich::rich_to_reasoning_adapter_digest() << "\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "RICH_TO_REASONING_ADAPTER_TESTS_FAIL " << error.what() << "\n";
    return 1;
  }
}
