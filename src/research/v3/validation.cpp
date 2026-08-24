#include "opforge/research/v3/validation.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

bool contains_canonical(const std::vector<semantic::Judgment>& values, const std::string& canonical) {
  return std::any_of(values.begin(), values.end(), [&](const auto& value) {
    return value.canonical() == canonical;
  });
}

bool has_forbidden_overlap(const ResearchKnowledge& knowledge) {
  for (const auto& forbidden : knowledge.forbidden_assumptions) {
    const auto key = forbidden.canonical();
    if (contains_canonical(knowledge.axioms, key) || contains_canonical(knowledge.trusted_facts, key) ||
        contains_canonical(knowledge.derived_trusted_facts, key)) {
      return true;
    }
  }
  return false;
}

bool has_known_open_overlap(const ResearchKnowledge& knowledge) {
  for (const auto& open : knowledge.unresolved_propositions) {
    const auto key = open.canonical();
    if (contains_canonical(knowledge.axioms, key) || contains_canonical(knowledge.trusted_facts, key) ||
        contains_canonical(knowledge.derived_trusted_facts, key)) {
      return true;
    }
  }
  return false;
}

}  // namespace

const char* to_string(ValidationStatus value) {
  switch (value) {
    case ValidationStatus::Valid: return "valid";
    case ValidationStatus::Invalid: return "invalid";
    case ValidationStatus::Unsupported: return "unsupported";
    case ValidationStatus::Unknown: return "unknown";
  }
  return "unknown";
}

std::string ValidationResult::canonical() const {
  return list("validation", {to_string(status), list("issues", issues)});
}

ValidationResult ResearchProblemValidator::validate(const ResearchProblem& problem) const {
  ValidationResult result;
  result.status = ValidationStatus::Valid;
  auto invalid = [&](std::string issue) {
    result.status = ValidationStatus::Invalid;
    result.issues.push_back(std::move(issue));
  };
  auto unsupported = [&](std::string issue) {
    if (result.status == ValidationStatus::Valid) result.status = ValidationStatus::Unsupported;
    result.issues.push_back(std::move(issue));
  };
  auto unknown = [&](std::string issue) {
    if (result.status == ValidationStatus::Valid) result.status = ValidationStatus::Unknown;
    result.issues.push_back(std::move(issue));
  };

  if (problem.metadata.problem_id.empty()) invalid("missing human-facing problem identifier");
  if (problem.theory.version.empty()) unknown("Theory version is not declared");
  if (!problem.metadata.theory_version.empty() && !problem.theory.version.empty() &&
      problem.metadata.theory_version != problem.theory.version) {
    invalid("metadata theory version disagrees with Theory version");
  }
  const auto expected_theory_id = semantic::deterministic_id("theory", problem.theory.canonical());
  if (problem.theory.id.empty()) unknown("Theory identity is not materialized");
  else if (problem.theory.id != expected_theory_id) invalid("Theory identity does not match canonical content");
  const auto expected_context_id = semantic::deterministic_id("context", problem.context.canonical());
  if (problem.context.id.empty()) unknown("Context identity is not materialized");
  else if (problem.context.id != expected_context_id) invalid("Context identity does not match canonical content");

  if (!problem.policy.deterministic) invalid("policy is not deterministic");
  if (problem.policy.allow_runtime_llm) invalid("runtime LLM is enabled");
  if (problem.policy.allow_numeric_guidance) invalid("numerical guidance is enabled");
  if (problem.policy.allow_automatic_trust_promotion) invalid("automatic trust promotion is enabled");

  switch (problem.question.kind) {
    case ResearchQuestionKind::TargetJudgment:
    case ResearchQuestionKind::Equivalence:
    case ResearchQuestionKind::Implication:
      if (!problem.question.target_judgment) invalid("question kind requires a target Judgment");
      break;
    case ResearchQuestionKind::Existence:
    case ResearchQuestionKind::Construction:
    case ResearchQuestionKind::Obstruction:
    case ResearchQuestionKind::Classification:
    case ResearchQuestionKind::OpenEnded:
      if (!problem.question.target_judgment && problem.question.subject.empty()) {
        invalid("question requires a target Judgment or subject");
      }
      break;
  }

  if (problem.question.target_judgment) {
    const auto& target = *problem.question.target_judgment;
    if (!problem.context.id.empty() && !target.context_id.empty() && target.context_id != problem.context.id) {
      invalid("target Judgment context disagrees with ResearchProblem Context");
    }
    for (const auto& operand : target.operands) {
      const auto typed = semantic::type_check(operand, problem.theory, problem.context);
      if (typed.status == semantic::TypeCheckStatus::Invalid) invalid("target Judgment has an invalid operand type");
      if (typed.status == semantic::TypeCheckStatus::Unknown) unknown("target Judgment operand type is unknown");
    }
    if (target.kind == semantic::JudgmentKind::Approximation ||
        target.kind == semantic::JudgmentKind::Correspondence ||
        target.kind == semantic::JudgmentKind::Analogy) {
      unsupported("target Judgment kind is outside the trusted equality fragment");
    }
  }

  if (has_forbidden_overlap(problem.knowledge)) invalid("forbidden assumption appears in trusted knowledge");
  if (has_known_open_overlap(problem.knowledge)) invalid("known and unresolved knowledge categories conflict");
  for (const auto& dependency : problem.knowledge.goal_dependencies) {
    std::string dependency_reason;
    if (!dependency.valid_for(problem.context, &dependency_reason))
      invalid("invalid goal dependency: " + dependency_reason);
  }
  if (!problem.knowledge.open_obligations.empty() && problem.knowledge.trusted_facts.empty() &&
      problem.knowledge.axioms.empty() && problem.knowledge.derived_trusted_facts.empty()) {
    unknown("open obligations have no trusted knowledge context");
  }

  const auto& budget = problem.scope.resources;
  if (budget.max_transitions != 0 && budget.max_generated_states != 0 &&
      budget.max_generated_states < budget.max_transitions + 1) {
    invalid("generated-state budget cannot cover the initial state plus transitions");
  }
  if (budget.max_transitions == 0 && budget.max_generated_states == 0 && budget.max_active_goals == 0 &&
      budget.max_proof_obligations == 0 && budget.max_verification_requests == 0 &&
      budget.max_strategy_attempts == 0 && budget.max_structural_budget == 0 &&
      budget.max_verification_budget == 0 && budget.max_runtime_ms == 0) {
    unknown("no bounded resource contract is declared");
  }

  if (result.status == ValidationStatus::Valid && problem.canonical().empty()) {
    unknown("canonical ResearchProblem representation is empty");
  }
  return result;
}

}  // namespace opforge::research::v3
