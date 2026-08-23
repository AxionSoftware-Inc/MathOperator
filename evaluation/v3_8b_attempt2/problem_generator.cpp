#include "problem_generator.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace opforge::evaluation::v38b_attempt2 {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

semantic::ExpressionPtr ref(const std::string& id) { return semantic::Expression::operator_reference(id); }
semantic::ExpressionPtr chain(const std::string& outer, semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(ref(outer), std::move(inner));
}

semantic::Judgment judgment(const semantic::Context& context, const semantic::ValidityRegime& regime,
                            semantic::JudgmentKind kind, const std::string& relation,
                            std::vector<semantic::ExpressionPtr> operands,
                            semantic::EpistemicStatus status = semantic::EpistemicStatus::StructuralDerivation) {
  semantic::Judgment value;
  value.kind = kind;
  value.context_id = context.id;
  value.regime = regime;
  value.relation_name = relation;
  value.operands = std::move(operands);
  value.status = status;
  value.refresh_id();
  return value;
}

void space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration value;
  value.name = id;
  value.dimension = 2;
  value.regularity = "C1";
  value.refresh_id();
  theory.add_space(std::move(value));
}

void operation(semantic::Theory& theory, const std::string& id,
               const std::string& domain, const std::string& codomain) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "attempt2_display_" + id;
  value.domain = semantic::TypeRef::named(domain);
  value.codomain = semantic::TypeRef::named(codomain);
  value.provenance = "v3.8b-attempt2-fresh-input";
  theory.add_operator(std::move(value));
}

const std::vector<std::string>& families() {
  static const std::vector<std::string> values = {
      "DIRECT_PROOF_CLOSURE", "MULTI_STEP_COMPOSITION", "AUXILIARY_LEMMA_DISCOVERY",
      "LEMMA_REUSE", "SHARED_LEMMA_MULTI_CONSUMER", "MULTIPLE_STRATEGY_BACKTRACKING",
      "VERIFICATION_FEEDBACK_REPAIR", "REVERIFICATION_AFTER_REPAIR", "EXACT_COUNTEREXAMPLE",
      "MISSING_PREMISE_OPEN", "UNSUPPORTED_LANGUAGE", "DISTRACTOR_RELEVANCE_SCOPE"};
  return values;
}

ExecutionMode mode(std::size_t family) {
  static const std::vector<ExecutionMode> values = {
      ExecutionMode::Direct, ExecutionMode::MultiStep, ExecutionMode::Auxiliary,
      ExecutionMode::Reuse, ExecutionMode::Shared, ExecutionMode::Backtracking,
      ExecutionMode::Repair, ExecutionMode::Reverification, ExecutionMode::Exact,
      ExecutionMode::Missing, ExecutionMode::Unsupported, ExecutionMode::Distractor};
  return values.at(family);
}

std::string expected(ExecutionMode value) {
  if (value == ExecutionMode::Direct || value == ExecutionMode::Reuse ||
      value == ExecutionMode::Shared || value == ExecutionMode::Repair ||
      value == ExecutionMode::Reverification) return "TARGET_PROVED";
  if (value == ExecutionMode::Exact) return "TARGET_FALSIFIED";
  if (value == ExecutionMode::Unsupported) return "UNSUPPORTED_LANGUAGE";
  return "OPEN_UNRESOLVED";
}

std::string escape(const std::string& value) {
  std::ostringstream out;
  for (const char c : value) {
    if (c == '\\') out << "\\\\";
    else if (c == '"') out << "\\\"";
    else if (c == '\n') out << "\\n";
    else out << c;
  }
  return out.str();
}

}  // namespace

const char* mode_name(ExecutionMode value) {
  switch (value) {
    case ExecutionMode::Direct: return "DIRECT_PROOF_CLOSURE";
    case ExecutionMode::MultiStep: return "MULTI_STEP_COMPOSITION";
    case ExecutionMode::Auxiliary: return "AUXILIARY_LEMMA_DISCOVERY";
    case ExecutionMode::Reuse: return "LEMMA_REUSE";
    case ExecutionMode::Shared: return "SHARED_LEMMA_MULTI_CONSUMER";
    case ExecutionMode::Backtracking: return "MULTIPLE_STRATEGY_BACKTRACKING";
    case ExecutionMode::Repair: return "VERIFICATION_FEEDBACK_REPAIR";
    case ExecutionMode::Reverification: return "REVERIFICATION_AFTER_REPAIR";
    case ExecutionMode::Exact: return "EXACT_COUNTEREXAMPLE";
    case ExecutionMode::Missing: return "MISSING_PREMISE_OPEN";
    case ExecutionMode::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case ExecutionMode::Distractor: return "DISTRACTOR_RELEVANCE_SCOPE";
  }
  return "UNKNOWN";
}

std::vector<CaseDescriptor> descriptors() {
  std::vector<CaseDescriptor> result;
  result.reserve(72);
  for (std::size_t family = 0; family < 12; ++family) {
    for (std::size_t slot = 0; slot < 6; ++slot) {
      const auto ordinal = family * 6 + slot;
      const auto selected = mode(family);
      result.push_back({"v38b2-case-" + std::to_string(ordinal + 1), families().at(family),
                        expected(selected), ordinal, slot == 0, selected});
    }
  }
  return result;
}

research::v3::ResearchProblem build_problem(const CaseDescriptor& descriptor) {
  ResearchProblem problem;
  const auto stem = "q" + std::to_string(descriptor.ordinal + 1);
  const auto p = stem + "_p";
  const auto q = stem + "_q";
  const auto r = stem + "_r";
  const auto helper = stem + "_h";
  const auto relation = descriptor.mode == ExecutionMode::Unsupported
                            ? "opaque_attempt2_relation"
                            : descriptor.ordinal % 2 == 0 ? "attempt2_defined_alias" : "defined";
  problem.metadata.problem_id = "attempt2-problem-" + std::to_string(descriptor.ordinal + 1);
  problem.metadata.provenance = "v3.8b-attempt2-frozen-solver-input";
  problem.metadata.theory_version = "v3.8b-attempt2-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "attempt2-fresh-structural-theory";
  for (const auto& suffix : {"x", "y", "z", "w"}) space(problem.theory, stem + "_" + suffix);
  operation(problem.theory, p, stem + "_x", stem + "_y");
  operation(problem.theory, q, stem + "_y", stem + "_z");
  operation(problem.theory, r, stem + "_z", stem + "_w");
  operation(problem.theory, helper, stem + "_x", stem + "_x");
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has,
       stem + "_structure", "declared"});
  problem.context.assumptions.push_back(
      {stem + "_assumption", "visible-at-input", std::nullopt, "", semantic::MigrationClass::FullyStructured});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  const auto defined = [&](const std::string& id) {
    return judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                    "defined", {ref(id)});
  };
  problem.theory.add_fact(defined(p));
  problem.theory.add_fact(defined(helper));
  if (descriptor.mode != ExecutionMode::Missing && descriptor.mode != ExecutionMode::Unsupported) {
    problem.theory.add_fact(defined(q));
    problem.theory.add_fact(judgment(problem.context, problem.context.active_regime,
                                     semantic::JudgmentKind::Implication, "composable", {ref(p), ref(q)}));
  }
  if (descriptor.mode == ExecutionMode::MultiStep || descriptor.mode == ExecutionMode::Auxiliary ||
      descriptor.mode == ExecutionMode::Shared || descriptor.mode == ExecutionMode::Backtracking ||
      descriptor.mode == ExecutionMode::Distractor) {
    problem.theory.add_fact(defined(r));
    problem.theory.add_fact(judgment(problem.context, problem.context.active_regime,
                                     semantic::JudgmentKind::Implication, "composable", {ref(q), ref(r)}));
  }
  if (descriptor.mode == ExecutionMode::Distractor) {
    for (std::size_t index = 0; index < 9; ++index)
      operation(problem.theory, stem + "_noise_" + std::to_string(index), stem + "_x", stem + "_x");
  }
  problem.theory.refresh_id();
  semantic::Judgment target;
  if (descriptor.mode == ExecutionMode::Direct || descriptor.mode == ExecutionMode::Distractor)
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness, relation, {ref(p)});
  else if (descriptor.mode == ExecutionMode::MultiStep || descriptor.mode == ExecutionMode::Auxiliary ||
           descriptor.mode == ExecutionMode::Repair || descriptor.mode == ExecutionMode::Reverification)
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      relation, {chain(r, chain(q, ref(p)))});
  else if (descriptor.mode == ExecutionMode::Reuse || descriptor.mode == ExecutionMode::Shared)
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness, relation, {ref(q)});
  else if (descriptor.mode == ExecutionMode::Backtracking)
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      relation, {chain(q, ref(p))});
  else if (descriptor.mode == ExecutionMode::Exact)
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Equality, "equals",
                      {semantic::Expression::literal("3", semantic::TypeRef::named("Scalar")),
                       semantic::Expression::literal("5", semantic::TypeRef::named("Scalar"))});
  else if (descriptor.mode == ExecutionMode::Missing)
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness, relation, {ref(r)});
  else
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Analogy,
                      relation, {ref(p), ref(q)});
  problem.question.kind = descriptor.mode == ExecutionMode::Exact ? ResearchQuestionKind::Obstruction
                                                                   : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "attempt2 fresh structural research problem";
  problem.question.relation = relation;
  problem.scope.theory_slices = {stem + "_x", stem + "_y", stem + "_z", stem + "_w"};
  problem.scope.allowed_constructor_families = {"v3.3-strategy", "v3.2-structural-generation",
                                                 "trusted-property-propagation", "exact-structural-counterexample"};
  problem.scope.bounds = {"research-depth=8", "frontier=24", "verification-rounds=3"};
  problem.scope.resources.max_transitions = 128;
  problem.scope.resources.max_generated_states = 256;
  problem.scope.resources.max_active_goals = 32;
  problem.scope.resources.max_proof_obligations = 64;
  problem.scope.resources.max_verification_requests = 16;
  problem.scope.resources.max_strategy_attempts = 32;
  problem.scope.resources.max_structural_budget = 192;
  problem.scope.resources.max_verification_budget = 32;
  problem.scope.resources.max_runtime_ms = 2000;
  problem.policy.selection_policy = "v3.8b-attempt2-frozen-policy";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  if (descriptor.mode != ExecutionMode::Unsupported)
    problem.relation_contracts.push_back(RelationContract::alias(
        "attempt2_defined_alias", "defined", "attempt2-explicit-relation-contract"));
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
  out << "{\n  \"schema\": \"opforge-v3.8b-attempt2-manifest-v1\",\n"
      << "  \"generation_seed\": \"v3.8b-attempt2-seed-20260823\",\n"
      << "  \"case_count\": 72,\n  \"family_count\": 12,\n  \"cases\": [\n";
  const auto cases = generated_cases();
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases[index];
    out << "    {\"case_id\":\"" << item.descriptor.case_id << "\",\"family\":\""
        << item.descriptor.family << "\",\"expected_evaluation_class\":\""
        << item.descriptor.expected_class << "\",\"ordinal\":" << item.descriptor.ordinal
        << ",\"ablation_subset\":" << (item.descriptor.ablation_subset ? "true" : "false")
        << ",\"problem_id\":\"" << item.problem.metadata.problem_id
        << "\",\"problem_digest\":\"" << item.problem.stable_id
        << "\",\"target_digest\":\"" << item.problem.question.target_judgment->id << "\"}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest() {
  return semantic::deterministic_id("v3.8b-attempt2-manifest", manifest_json());
}

bool preflight_validate(std::string* reason) {
  const auto cases = generated_cases();
  if (cases.size() != 72) { if (reason) *reason = "expected 72 cases"; return false; }
  std::vector<std::string> ids, problems, targets;
  for (const auto& item : cases) {
    if (!item.problem.valid()) { if (reason) *reason = "invalid problem " + item.descriptor.case_id; return false; }
    if (item.descriptor.case_id.find("v38_fresh") != std::string::npos ||
        item.descriptor.case_id.find("v38b-fresh") != std::string::npos ||
        item.problem.metadata.problem_id.find("attempt2") == std::string::npos) {
      if (reason) *reason = "freshness identity violation";
      return false;
    }
    if (item.descriptor.mode == ExecutionMode::Unsupported) {
      if (resolve_relation(item.problem, item.problem.question.relation).usable()) {
        if (reason) *reason = "unsupported relation resolved";
        return false;
      }
    } else {
      std::string contract_reason;
      if (!relation_contracts_valid(item.problem, &contract_reason)) {
        if (reason) *reason = "relation contract invalid: " + contract_reason;
        return false;
      }
    }
    ids.push_back(item.descriptor.case_id);
    problems.push_back(item.problem.stable_id);
    targets.push_back(item.problem.question.target_judgment->id);
  }
  auto unique = [](std::vector<std::string> values) {
    std::sort(values.begin(), values.end());
    return std::adjacent_find(values.begin(), values.end()) == values.end();
  };
  if (!unique(ids) || !unique(problems) || !unique(targets)) {
    if (reason) *reason = "fresh IDs are not unique";
    return false;
  }
  return true;
}

}  // namespace opforge::evaluation::v38b_attempt2
