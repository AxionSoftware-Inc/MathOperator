#include "problem_generator.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace opforge::evaluation::v38b {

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
                            semantic::EpistemicStatus status = semantic::EpistemicStatus::StructuralDerivation) {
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
  operation.name = "display_b8_" + id;
  operation.domain = semantic::TypeRef::named(domain);
  operation.codomain = semantic::TypeRef::named(codomain);
  operation.provenance = "fresh-v3.8b-structural-input";
  theory.add_operator(std::move(operation));
}

ExecutionMode mode_for(std::size_t family_index) {
  static const std::vector<ExecutionMode> modes = {
      ExecutionMode::DirectProof, ExecutionMode::MultiStep,
      ExecutionMode::AuxiliaryLemma, ExecutionMode::LemmaReuse,
      ExecutionMode::SharedLemma, ExecutionMode::Backtracking,
      ExecutionMode::Repair, ExecutionMode::Reverification,
      ExecutionMode::ExactCounterexample, ExecutionMode::MissingPremise,
      ExecutionMode::Unsupported, ExecutionMode::Distractor};
  return modes.at(family_index);
}

std::string family_for(std::size_t family_index) {
  static const std::vector<std::string> families = {
      "DIRECT_PROOF_CLOSURE", "MULTI_STEP_COMPOSITION", "AUXILIARY_LEMMA_DISCOVERY",
      "LEMMA_REUSE", "SHARED_LEMMA_MULTI_CONSUMER", "MULTIPLE_STRATEGY_BACKTRACKING",
      "VERIFICATION_FEEDBACK_REPAIR", "REVERIFICATION_AFTER_REPAIR", "EXACT_COUNTEREXAMPLE",
      "MISSING_PREMISE_OPEN", "UNSUPPORTED_LANGUAGE", "DISTRACTOR_RELEVANCE_SCOPE"};
  return families.at(family_index);
}

std::string expected_for(ExecutionMode mode) {
  switch (mode) {
    case ExecutionMode::DirectProof: return "TARGET_PROVED";
    case ExecutionMode::LemmaReuse: return "TARGET_PROVED";
    case ExecutionMode::SharedLemma: return "TARGET_PROVED";
    case ExecutionMode::Repair: return "TARGET_PROVED";
    case ExecutionMode::Reverification: return "TARGET_PROVED";
    case ExecutionMode::ExactCounterexample: return "TARGET_FALSIFIED";
    case ExecutionMode::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case ExecutionMode::MissingPremise: return "OPEN_UNRESOLVED";
    default: return "OPEN_UNRESOLVED";
  }
}

}  // namespace

const char* mode_name(ExecutionMode mode) {
  switch (mode) {
    case ExecutionMode::DirectProof: return "DIRECT_PROOF_CLOSURE";
    case ExecutionMode::MultiStep: return "MULTI_STEP_COMPOSITION";
    case ExecutionMode::AuxiliaryLemma: return "AUXILIARY_LEMMA_DISCOVERY";
    case ExecutionMode::LemmaReuse: return "LEMMA_REUSE";
    case ExecutionMode::SharedLemma: return "SHARED_LEMMA_MULTI_CONSUMER";
    case ExecutionMode::Backtracking: return "MULTIPLE_STRATEGY_BACKTRACKING";
    case ExecutionMode::Repair: return "VERIFICATION_FEEDBACK_REPAIR";
    case ExecutionMode::Reverification: return "REVERIFICATION_AFTER_REPAIR";
    case ExecutionMode::ExactCounterexample: return "EXACT_COUNTEREXAMPLE";
    case ExecutionMode::MissingPremise: return "MISSING_PREMISE_OPEN";
    case ExecutionMode::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case ExecutionMode::Distractor: return "DISTRACTOR_RELEVANCE_SCOPE";
  }
  return "UNKNOWN";
}

std::vector<CaseDescriptor> descriptors() {
  std::vector<CaseDescriptor> result;
  result.reserve(72);
  for (std::size_t family_index = 0; family_index < 12; ++family_index) {
    for (std::size_t slot = 0; slot < 6; ++slot) {
      const auto ordinal = family_index * 6 + slot;
      const auto mode = mode_for(family_index);
      CaseDescriptor descriptor;
      descriptor.case_id = "v38b-fresh-case-" + std::to_string(ordinal + 1);
      descriptor.family = family_for(family_index);
      descriptor.expected_class = expected_for(mode);
      descriptor.ordinal = ordinal;
      descriptor.ablation_subset = slot == 0;
      descriptor.mode = mode;
      result.push_back(std::move(descriptor));
    }
  }
  return result;
}

ResearchProblem build_problem(const CaseDescriptor& descriptor) {
  using namespace opforge;
  using namespace opforge::research::v3;

  const auto stem = "b8g" + std::to_string(descriptor.ordinal + 1);
  const auto a = stem + "_alpha";
  const auto b = stem + "_beta";
  const auto c = stem + "_gamma";
  const auto helper = stem + "_helper";
  const auto target_relation = descriptor.mode == ExecutionMode::Unsupported
                                   ? "opaque_b8_relation"
                                   : (descriptor.ordinal % 3 == 0 ? "b8_defined_alias" : "defined");

  ResearchProblem problem;
  problem.metadata.problem_id = "b8-problem-canonical-" + std::to_string(descriptor.ordinal + 1);
  problem.metadata.provenance = "v3.8b-frozen-solver-input";
  problem.metadata.theory_version = "v3.8b-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3.8b-fresh-theory";

  for (const auto& suffix : {"domain", "middle", "codomain", "aux"}) {
    add_space(problem.theory, stem + "_" + suffix);
  }
  add_operator(problem.theory, a, stem + "_domain", stem + "_middle");
  add_operator(problem.theory, b, stem + "_middle", stem + "_codomain");
  add_operator(problem.theory, c, stem + "_codomain", stem + "_aux");
  add_operator(problem.theory, helper, stem + "_domain", stem + "_domain");

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_regime", "structured"});
  problem.context.assumptions.push_back(
      {stem + "_assumption", "visible", std::nullopt, "", semantic::MigrationClass::FullyStructured});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  const auto defined = [&](const std::string& op) {
    return judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                    "defined", {op_ref(op)});
  };
  const auto composable = [&](const std::string& left, const std::string& right) {
    return judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Implication,
                    "composable", {op_ref(left), op_ref(right)});
  };
  problem.theory.add_fact(defined(a));
  problem.theory.add_fact(defined(helper));
  if (descriptor.mode != ExecutionMode::MissingPremise && descriptor.mode != ExecutionMode::Unsupported) {
    problem.theory.add_fact(defined(b));
    problem.theory.add_fact(composable(a, b));
  }
  if (descriptor.mode == ExecutionMode::AuxiliaryLemma || descriptor.mode == ExecutionMode::MultiStep ||
      descriptor.mode == ExecutionMode::SharedLemma || descriptor.mode == ExecutionMode::Backtracking ||
      descriptor.mode == ExecutionMode::Distractor) {
    problem.theory.add_fact(defined(c));
    problem.theory.add_fact(composable(b, c));
  }
  if (descriptor.mode == ExecutionMode::Distractor) {
    for (std::size_t index = 0; index < 10; ++index) {
      add_operator(problem.theory, stem + "_noise_" + std::to_string(index),
                   stem + "_domain", stem + "_domain");
    }
  }
  problem.theory.refresh_id();

  semantic::Judgment target;
  if (descriptor.mode == ExecutionMode::DirectProof || descriptor.mode == ExecutionMode::Distractor) {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      target_relation, {op_ref(a)});
  } else if (descriptor.mode == ExecutionMode::MultiStep || descriptor.mode == ExecutionMode::AuxiliaryLemma ||
             descriptor.mode == ExecutionMode::Repair || descriptor.mode == ExecutionMode::Reverification) {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      target_relation, {compose(c, compose(b, op_ref(a)))});
  } else if (descriptor.mode == ExecutionMode::LemmaReuse || descriptor.mode == ExecutionMode::SharedLemma) {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      target_relation, {op_ref(b)});
  } else if (descriptor.mode == ExecutionMode::Backtracking) {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      target_relation, {compose(b, op_ref(a))});
  } else if (descriptor.mode == ExecutionMode::ExactCounterexample) {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Equality,
                      "equals", {semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")),
                                  semantic::Expression::literal("2", semantic::TypeRef::named("Scalar"))});
  } else if (descriptor.mode == ExecutionMode::MissingPremise) {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Definedness,
                      target_relation, {op_ref(c)});
  } else {
    target = judgment(problem.context, problem.context.active_regime, semantic::JudgmentKind::Analogy,
                      target_relation, {op_ref(a), op_ref(b)});
  }

  problem.question.kind = descriptor.mode == ExecutionMode::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh post-remediation structural research input";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_domain", stem + "_middle", stem + "_codomain", stem + "_aux"};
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
  problem.policy.selection_policy = "v3.8b-frozen-structural-policy";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  if (descriptor.mode != ExecutionMode::Unsupported) {
    problem.relation_contracts.push_back(
        RelationContract::alias("b8_defined_alias", "defined", "v3.8b-explicit-relation-contract"));
  }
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
  out << "{\n  \"schema\": \"opforge-v3.8b-fresh-manifest-v1\",\n"
      << "  \"generation_seed\": \"v3.8b-fresh-seed-20260823\",\n"
      << "  \"case_count\": 72,\n  \"family_count\": 12,\n  \"cases\": [\n";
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
  return semantic::deterministic_id("v3.8b-fresh-manifest", manifest_json());
}

bool preflight_validate(std::string* reason) {
  const auto cases = generated_cases();
  if (cases.size() != 72) {
    if (reason) *reason = "case count is not 72";
    return false;
  }
  std::vector<std::string> ids;
  std::vector<std::string> problem_ids;
  std::vector<std::string> problem_digests;
  std::vector<std::string> target_digests;
  for (const auto& item : cases) {
    if (!item.problem.valid()) {
      if (reason) *reason = "invalid ResearchProblem: " + item.descriptor.case_id;
      return false;
    }
    if (item.problem.metadata.problem_id.find("v38_fresh_case") != std::string::npos ||
        item.problem.metadata.problem_id.find("u38_") != std::string::npos) {
      if (reason) *reason = "historical identity leaked into new problem";
      return false;
    }
    ids.push_back(item.descriptor.case_id);
    problem_ids.push_back(item.problem.metadata.problem_id);
    problem_digests.push_back(item.problem.stable_id);
    target_digests.push_back(item.problem.question.target_judgment->id);
    if (item.descriptor.mode == ExecutionMode::Unsupported) {
      if (resolve_relation(item.problem, item.problem.question.relation).usable()) {
        if (reason) *reason = "unsupported relation unexpectedly usable";
        return false;
      }
    } else {
      std::string contract_reason;
      if (!relation_contracts_valid(item.problem, &contract_reason)) {
        if (reason) *reason = "positive relation contract invalid: " + contract_reason;
        return false;
      }
    }
  }
  auto unique = [](const std::vector<std::string>& values) {
    auto copy = values;
    std::sort(copy.begin(), copy.end());
    return std::adjacent_find(copy.begin(), copy.end()) == copy.end();
  };
  if (!unique(ids) || !unique(problem_ids) || !unique(problem_digests) || !unique(target_digests)) {
    if (reason) *reason = "fresh identity collision";
    return false;
  }
  return true;
}

}  // namespace opforge::evaluation::v38b
