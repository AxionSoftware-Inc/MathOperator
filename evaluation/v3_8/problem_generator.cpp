#include "problem_generator.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <utility>

namespace opforge::evaluation::v38 {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
    switch (ch) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << ch; break;
    }
  }
  return out.str();
}

semantic::ExpressionPtr op_ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(const std::string& outer, semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(op_ref(outer), std::move(inner));
}

semantic::Judgment judgment(const semantic::Context& context,
                            const semantic::ValidityRegime& regime,
                            semantic::JudgmentKind kind,
                            std::string relation,
                            std::vector<semantic::ExpressionPtr> operands,
                            semantic::EpistemicStatus status = semantic::EpistemicStatus::StructuralCandidate) {
  semantic::Judgment result;
  result.kind = kind;
  result.context_id = context.id;
  result.regime = regime;
  result.relation_name = std::move(relation);
  result.operands = std::move(operands);
  result.status = status;
  result.refresh_id();
  return result;
}

void add_space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration space;
  space.name = id;
  space.dimension = 1;
  space.regularity = "C0";
  space.refresh_id();
  theory.add_space(std::move(space));
}

void add_operator(semantic::Theory& theory, const std::string& id,
                  const std::string& domain, const std::string& codomain) {
  semantic::OperatorDeclaration operation;
  operation.id = id;
  operation.name = "fresh_display_" + id;
  operation.domain = semantic::TypeRef::named(domain);
  operation.codomain = semantic::TypeRef::named(codomain);
  operation.provenance = "deterministic-fresh-structural-input";
  operation.refresh_id();
  theory.add_operator(std::move(operation));
}

void add_structural_premises(semantic::Theory& theory, const semantic::Context& context,
                             const semantic::ValidityRegime& regime,
                             const std::string& a, const std::string& b,
                             const std::string& c, std::size_t ordinal) {
  theory.add_fact(judgment(context, regime, semantic::JudgmentKind::Definedness,
                           "u38_typed", {op_ref(a)}, semantic::EpistemicStatus::StructuralDerivation));
  theory.add_fact(judgment(context, regime, semantic::JudgmentKind::Definedness,
                           "u38_typed", {op_ref(b)}, semantic::EpistemicStatus::StructuralDerivation));
  theory.add_fact(judgment(context, regime, semantic::JudgmentKind::Implication,
                           "u38_composable", {op_ref(a), op_ref(b)},
                           semantic::EpistemicStatus::StructuralDerivation));
  if (ordinal % 2 == 0) {
    theory.add_fact(judgment(context, regime, semantic::JudgmentKind::Implication,
                             "u38_composable", {op_ref(b), op_ref(c)},
                             semantic::EpistemicStatus::StructuralDerivation));
  }
}

std::string family_for(std::size_t slot) {
  static const std::vector<std::string> families = {
      "direct_structural_consequence", "multi_step_composition_property",
      "decomposition_required", "auxiliary_lemma_discovery", "lemma_reuse",
      "multiple_strategy_alternatives", "backtracking_required", "missing_premise_open",
      "verification_feedback_repair", "exact_counterexample", "unsupported_formal_fragment",
      "distractor_heavy_relevance"};
  return families.at(slot % families.size());
}

std::string expected_for(const std::string& family) {
  if (family == "direct_structural_consequence" || family == "lemma_reuse") return "TARGET_PROVED";
  if (family == "exact_counterexample") return "TARGET_FALSIFIED";
  if (family == "unsupported_formal_fragment") return "UNSUPPORTED_LANGUAGE";
  if (family == "multiple_strategy_alternatives" || family == "backtracking_required") {
    return "FRONTIER_EXHAUSTED_RELATIVE";
  }
  return "OPEN_UNRESOLVED";
}

}  // namespace

std::vector<CaseDescriptor> descriptors() {
  std::vector<CaseDescriptor> result;
  result.reserve(48);
  for (std::size_t ordinal = 0; ordinal < 48; ++ordinal) {
    const auto family = family_for(ordinal / 4);
    CaseDescriptor descriptor;
    descriptor.case_id = "v38_fresh_case_" + std::to_string(ordinal + 1);
    descriptor.family = family;
    descriptor.expected_class = expected_for(family);
    descriptor.ordinal = ordinal;
    descriptor.ablation_subset = ordinal % 4 == 0;
    result.push_back(std::move(descriptor));
  }
  return result;
}

research::v3::ResearchProblem build_problem(const CaseDescriptor& descriptor) {
  using namespace opforge;
  using namespace opforge::research::v3;

  const auto ordinal = descriptor.ordinal;
  const auto stem = "u38p_" + std::to_string(ordinal + 1);
  const auto a = stem + "_op_a";
  const auto b = stem + "_op_b";
  const auto c = stem + "_op_c";

  ResearchProblem problem;
  // This is mathematical input identity, not an evaluator case ID.
  problem.metadata.problem_id = "u38_problem_content_" + std::to_string(ordinal + 1);
  problem.metadata.provenance = "deterministic-fresh-structural-input";
  problem.metadata.theory_version = "core-v3-structural-input-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "fresh-untouched-structural-theory";

  for (const auto& suffix : {"s0", "s1", "s2", "s3"}) add_space(problem.theory, stem + "_" + suffix);
  add_operator(problem.theory, a, stem + "_s0", stem + "_s1");
  add_operator(problem.theory, b, stem + "_s1", stem + "_s2");
  add_operator(problem.theory, c, stem + "_s2", stem + "_s3");
  if (descriptor.family == "distractor_heavy_relevance") {
    for (std::size_t index = 0; index < 12; ++index) {
      add_operator(problem.theory, stem + "_distractor_" + std::to_string(index),
                   stem + "_s0", stem + "_s0");
    }
  }

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, stem + "_domain", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  add_structural_premises(problem.theory, problem.context, problem.context.active_regime, a, b, c, ordinal);

  semantic::Judgment target;
  const auto composition = compose(c, compose(b, op_ref(a)));
  if (descriptor.family == "direct_structural_consequence" ||
      descriptor.family == "distractor_heavy_relevance") {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      "u38_defined", {op_ref(a)});
  } else if (descriptor.family == "multi_step_composition_property" ||
             descriptor.family == "decomposition_required" ||
             descriptor.family == "auxiliary_lemma_discovery" ||
             descriptor.family == "missing_premise_open" ||
             descriptor.family == "verification_feedback_repair") {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      "u38_defined", {composition});
  } else if (descriptor.family == "lemma_reuse") {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::GenericRelation,
                      "u38_reusable_property", {op_ref(a)});
  } else if (descriptor.family == "exact_counterexample") {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Equality,
                      "u38_exact_claim", {semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")),
                                           semantic::Expression::literal("2", semantic::TypeRef::named("Scalar"))});
  } else if (descriptor.family == "unsupported_formal_fragment") {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Analogy,
                      "u38_unsupported_analogy", {op_ref(a), op_ref(b)});
  } else {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::GenericRelation,
                      descriptor.family == "backtracking_required" ? "u38_backtrack_target" : "u38_alternative_target",
                      {op_ref(b)});
  }

  problem.theory.refresh_id();
  problem.question.kind = descriptor.family == "exact_counterexample"
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh structural research input";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_s0", stem + "_s1", stem + "_s2", stem + "_s3"};
  problem.scope.allowed_constructor_families = {
      "v3.3-strategy", "v3.2-structural-generation", "trusted-property-propagation",
      "trusted-executable-equality", "exact-structural-counterexample", "typed-intermediate-object"};
  problem.scope.bounds = {"research-depth=8", "frontier=24", "verification-rounds=2"};
  problem.scope.resources.max_transitions = 128;
  problem.scope.resources.max_generated_states = 256;
  problem.scope.resources.max_active_goals = 32;
  problem.scope.resources.max_proof_obligations = 64;
  problem.scope.resources.max_verification_requests = 16;
  problem.scope.resources.max_strategy_attempts = 32;
  problem.scope.resources.max_structural_budget = 192;
  problem.scope.resources.max_verification_budget = 32;
  problem.scope.resources.max_runtime_ms = 2000;
  problem.policy.selection_policy = "structural-only-placeholder";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.refresh_id();
  return problem;
}

std::vector<GeneratedCase> generated_cases() {
  std::vector<GeneratedCase> result;
  for (const auto& descriptor : descriptors()) result.push_back({descriptor, build_problem(descriptor)});
  return result;
}

std::string manifest_json() {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8-fresh-manifest-v1\",\n"
      << "  \"generation_seed\": \"u38-deterministic-seed-20260823\",\n"
      << "  \"case_count\": 48,\n  \"cases\": [\n";
  const auto cases = generated_cases();
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases[index];
    out << "    {\"case_id\":\"" << json_escape(item.descriptor.case_id)
        << "\",\"family\":\"" << json_escape(item.descriptor.family)
        << "\",\"expected_evaluation_class\":\"" << item.descriptor.expected_class
        << "\",\"ordinal\":" << item.descriptor.ordinal
        << ",\"ablation_subset\":" << (item.descriptor.ablation_subset ? "true" : "false")
        << ",\"problem_id\":\"" << item.problem.metadata.problem_id
        << "\",\"problem_digest\":\"" << item.problem.stable_id
        << "\",\"target_digest\":\"" << item.problem.question.target_judgment->id << "\"}";
    if (index + 1 != cases.size()) out << ',';
    out << '\n';
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest() {
  return semantic::deterministic_id("v3.8-fresh-manifest", manifest_json());
}

}  // namespace opforge::evaluation::v38
