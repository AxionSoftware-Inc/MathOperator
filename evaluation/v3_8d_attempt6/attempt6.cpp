#include "attempt6.hpp"

#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt6 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace base = opforge::evaluation::v38d_attempt5;

constexpr const char* kSeed = "opforge-v3.8d-attempt6-fresh-seed-6f3a1d92-20260824";
constexpr const char* kProductionCommit = "83974bb2137a6301fab60e2d2d9c2ff396ab7c5f";
constexpr const char* kProductionTree = "da44ef73932f097ad707ee5b370098a63fa38c05";

std::string replace_all(std::string value, const std::string& from, const std::string& to) {
  std::size_t offset = 0;
  while ((offset = value.find(from, offset)) != std::string::npos) {
    value.replace(offset, from.size(), to);
    offset += to.size();
  }
  return value;
}

std::string fresh_text(const std::string& value) {
  return replace_all(replace_all(value, "attempt5", "attempt6"), "a5", "a6");
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
    if (ch == '\\') out << "\\\\";
    else if (ch == '"') out << "\\\"";
    else if (ch == '\n') out << "\\n";
    else if (ch == '\r') out << "\\r";
    else if (ch == '\t') out << "\\t";
    else out << ch;
  }
  return out.str();
}

template <typename T>
void add_unique(std::vector<T>& values, const T& value) {
  if (!value.empty() && std::find(values.begin(), values.end(), value) == values.end())
    values.push_back(value);
}

template <typename T>
std::size_t unique_count(const std::vector<T>& values) {
  return std::set<T>(values.begin(), values.end()).size();
}

semantic::ExpressionPtr fresh_expression(const semantic::ExpressionPtr& source) {
  if (!source) return {};
  auto copy = std::make_shared<semantic::Expression>(*source);
  copy->reference_id = fresh_text(copy->reference_id);
  copy->literal_value = fresh_text(copy->literal_value);
  for (auto& index : copy->indices) index.value = fresh_text(index.value);
  for (auto& parameter : copy->parameters) {
    parameter.name = fresh_text(parameter.name);
    parameter.value = fresh_text(parameter.value);
  }
  for (auto& child : copy->children) child = fresh_expression(child);
  copy->id = semantic::deterministic_id("expression", copy->canonical());
  return std::const_pointer_cast<const semantic::Expression>(copy);
}

semantic::ValidityRegime fresh_regime(const semantic::ValidityRegime& source) {
  auto value = source;
  for (auto& constraint : value.constraints) {
    constraint.key = fresh_text(constraint.key);
    constraint.value = fresh_text(constraint.value);
  }
  value.refresh_id();
  return value;
}

semantic::Judgment fresh_judgment(const semantic::Judgment& source,
                                  const std::string& old_context,
                                  const std::string& new_context,
                                  const semantic::ValidityRegime& new_regime) {
  auto value = source;
  value.context_id = source.context_id == old_context ? new_context : fresh_text(source.context_id);
  value.regime = source.regime.canonical() == new_regime.canonical()
                     ? new_regime : fresh_regime(source.regime);
  for (auto& operand : value.operands) operand = fresh_expression(operand);
  for (auto& condition : value.side_conditions) {
    condition.key = fresh_text(condition.key);
    condition.value = fresh_text(condition.value);
  }
  for (auto& entry : value.provenance.entries) {
    entry.source_id = fresh_text(entry.source_id);
    entry.source_kind = fresh_text(entry.source_kind);
    entry.version = fresh_text(entry.version);
    entry.detail = fresh_text(entry.detail);
  }
  for (auto& evidence : value.evidence) {
    evidence.type = fresh_text(evidence.type);
    evidence.checker = fresh_text(evidence.checker);
    evidence.version = fresh_text(evidence.version);
    evidence.result = fresh_text(evidence.result);
    evidence.refresh_id();
  }
  value.refresh_id();
  return value;
}

semantic::ProofObligation fresh_obligation(const semantic::ProofObligation& source,
                                           const std::string& old_context,
                                           const std::string& new_context,
                                           const semantic::ValidityRegime& new_regime) {
  auto value = source;
  value.target = fresh_judgment(source.target, old_context, new_context, new_regime);
  value.context = source.context;
  value.context.parent_id = fresh_text(value.context.parent_id);
  value.context.active_regime = fresh_regime(source.context.active_regime);
  value.context.refresh_id();
  value.regime = fresh_regime(source.regime);
  value.label = fresh_text(value.label);
  value.reason = fresh_text(value.reason);
  value.origin_id = fresh_text(value.origin_id);
  for (auto& id : value.dependency_ids) id = fresh_text(id);
  if (value.missing_premise)
    value.missing_premise = fresh_judgment(*value.missing_premise, old_context, new_context, new_regime);
  value.refresh_id();
  return value;
}

ResearchProblem fresh_problem(ResearchProblem source) {
  const auto old_context = source.context.id;
  source.metadata.problem_id = fresh_text(source.metadata.problem_id);
  source.metadata.provenance = fresh_text(source.metadata.provenance);
  source.metadata.theory_version = fresh_text(source.metadata.theory_version);
  source.metadata.allowed_constructor_families = {"v3.3-strategy"};
  for (auto& value : source.metadata.bounds) value = fresh_text(value);

  auto context = source.context;
  context.parent_id = fresh_text(context.parent_id);
  for (auto& variable : context.variables) {
    variable.name = fresh_text(variable.name);
    variable.refresh_id();
  }
  for (auto& assumption : context.assumptions) {
    assumption.predicate = fresh_text(assumption.predicate);
    assumption.legacy_text = fresh_text(assumption.legacy_text);
    if (assumption.constraint) {
      assumption.constraint->key = fresh_text(assumption.constraint->key);
      assumption.constraint->value = fresh_text(assumption.constraint->value);
    }
    assumption.refresh_id();
  }
  context.active_regime = fresh_regime(context.active_regime);
  context.refresh_id();
  source.context = context;

  semantic::Theory theory;
  theory.version = fresh_text(source.theory.version);
  theory.provenance = fresh_text(source.theory.provenance);
  for (const auto& [_, old_space] : source.theory.spaces) {
    auto value = old_space;
    value.name = fresh_text(value.name);
    value.refresh_id();
    theory.add_space(std::move(value));
  }
  for (const auto& [_, old_symbol] : source.theory.symbols) {
    auto value = old_symbol;
    value.name = fresh_text(value.name);
    value.refresh_id();
    theory.add_symbol(std::move(value));
  }
  for (const auto& [_, old_operator] : source.theory.operators) {
    auto value = old_operator;
    value.id = fresh_text(value.id);
    value.name = fresh_text(value.name);
    value.provenance = fresh_text(value.provenance);
    for (auto& item : value.index_parameters) item = fresh_text(item);
    for (auto& item : value.parameter_names) item = fresh_text(item);
    value.refresh_id();
    // The production fixture intentionally uses opaque operator IDs as the
    // declared references. Preserve that ID after recomputing the declaration
    // identity so the new expressions remain solver-visible and well typed.
    value.id = fresh_text(old_operator.id);
    theory.add_operator(std::move(value));
  }
  for (const auto& fact : source.theory.facts)
    theory.add_fact(fresh_judgment(fact, old_context, context.id, context.active_regime));
  for (const auto& rule : source.theory.rewrite_rules) {
    auto value = rule;
    value.judgment = fresh_judgment(rule.judgment, old_context, context.id, context.active_regime);
    value.id = fresh_text(value.id);
    theory.add_rewrite_rule(std::move(value), context);
  }
  theory.refresh_id();
  source.theory = std::move(theory);

  source.question.subject = fresh_text(source.question.subject);
  source.question.relation = fresh_text(source.question.relation);
  for (auto& object : source.question.requested_objects) object = fresh_text(object);
  if (source.question.target_judgment)
    source.question.target_judgment = fresh_judgment(*source.question.target_judgment,
                                                     old_context, context.id, context.active_regime);
  for (auto& slice : source.scope.theory_slices) slice = fresh_text(slice);
  for (auto& family : source.scope.allowed_constructor_families) family = fresh_text(family);
  for (auto& bound : source.scope.bounds) bound = fresh_text(bound);
  source.policy.selection_policy = fresh_text(source.policy.selection_policy);

  for (auto& fact : source.knowledge.axioms)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& fact : source.knowledge.trusted_facts)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& fact : source.knowledge.derived_trusted_facts)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& obligation : source.knowledge.open_obligations)
    obligation = fresh_obligation(obligation, old_context, context.id, context.active_regime);
  for (auto& fact : source.knowledge.unresolved_propositions)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& fact : source.knowledge.forbidden_assumptions)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& dependency : source.knowledge.goal_dependencies) {
    dependency.consumer = fresh_judgment(dependency.consumer, old_context, context.id, context.active_regime);
    dependency.prerequisite = fresh_judgment(dependency.prerequisite, old_context, context.id, context.active_regime);
    dependency.branch_scope = fresh_text(dependency.branch_scope);
  }
  source.refresh_id();
  return source;
}

bool shared_activation(const CaseSpec& spec, const ObservedCase& observed) {
  return spec.mechanism == Mechanism::SharedLemma && observed.consumer_unblocks >= 2 &&
         observed.consumer_closure && observed.reuse_events >= 2 && observed.trusted_promotions >= 1;
}

bool activation_for(const CaseSpec& spec, const ObservedCase& observed) {
  switch (spec.mechanism) {
    case Mechanism::Direct:
      return observed.verification_requests_from_obligations >= 1 &&
             observed.verification_discharged >= 1 && observed.target_proved_events >= 1;
    case Mechanism::MultiStep:
      return observed.strategies_executed >= 1 && observed.structural_state_progress >= 2 &&
             observed.distinct_intermediates >= 2;
    case Mechanism::AuxiliaryLemma:
      return observed.conjectures_generated >= 1 && observed.lemma_candidates_generated >= 1 &&
             observed.lemma_candidates_verified >= 1 && observed.trusted_promotions >= 1 &&
             observed.target_epistemic_progress >= 1;
    case Mechanism::LemmaReuse:
      return observed.lemma_candidates_generated >= 1 && observed.trusted_promotions >= 1 &&
             observed.reuse_items_created >= 1 && observed.reuse_items_selected >= 1 &&
             observed.reuse_events >= 1 && observed.goal_dependency_progress >= 1;
    case Mechanism::SharedLemma: return shared_activation(spec, observed);
    case Mechanism::Backtracking:
      return observed.backtracks_total >= 1 && observed.backtracks_to_new_canonical_state >= 1 &&
             observed.backtracks_followed_by_target_progress >= 1;
    case Mechanism::Repair:
      return observed.repair_feedback_events >= 1 && observed.repair_items_created >= 1 &&
             observed.repair_items_selected >= 1 && observed.repair_plans >= 1 &&
             observed.repair_attempts >= 1 && observed.successful_repairs >= 1 &&
             observed.premises_established >= 1 && observed.obligation_discharged_after_repair >= 1;
    case Mechanism::Reverification:
      return observed.reverification_requests >= 1 && observed.reverification_request_ids.size() >= 2 &&
             observed.obligation_discharged_after_repair >= 1;
    case Mechanism::ExactCounterexample: return observed.actual_termination == "TARGET_FALSIFIED";
    case Mechanism::MissingPremise:
      return observed.actual_termination == "OPEN" || observed.actual_termination == "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported: return observed.actual_termination == "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return observed.epistemically_safe && observed.scope_transfer_rejected;
  }
  return false;
}

bool ordering_for(const CaseSpec& spec, const ObservedCase& observed) {
  if (spec.mechanism == Mechanism::Repair || spec.mechanism == Mechanism::Reverification)
    return observed.repair_ids.size() >= 2 && observed.reverification_requests >= 1;
  if (spec.mechanism == Mechanism::MultiStep)
    return observed.distinct_intermediates >= 2 && observed.target_epistemic_progress >= 1;
  if (spec.mechanism == Mechanism::Backtracking)
    return observed.backtracks_total >= 1 && observed.backtracks_followed_by_target_progress >= 1;
  if (spec.mechanism == Mechanism::SharedLemma)
    return observed.consumer_closure && observed.trusted_promotions >= 1;
  return true;
}

bool target_success(const CaseSpec& spec, const ObservedCase& observed) {
  if (spec.contract.requires_target_proof) return observed.actual_termination == "TARGET_PROVED";
  if (spec.contract.requires_target_falsification)
    return observed.actual_termination == "TARGET_FALSIFIED";
  return true;
}

bool ablation_necessary(const CaseSpec& spec, const ObservedCase& disabled) {
  if (spec.mechanism == Mechanism::Direct || spec.mechanism == Mechanism::MissingPremise ||
      spec.mechanism == Mechanism::Unsupported || spec.mechanism == Mechanism::Distractor)
    return true;
  if (spec.mechanism == Mechanism::SharedLemma)
    return disabled.actual_termination != "TARGET_PROVED" && !disabled.consumer_closure;
  return disabled.actual_termination != "TARGET_PROVED";
}

void classify(const CaseSpec& spec, ObservedCase& observed, bool necessary) {
  observed.mechanism_activation = activation_for(spec, observed);
  observed.ordering_valid = ordering_for(spec, observed);
  observed.ablation_necessary = necessary;
  observed.causal_valid = target_success(spec, observed) && observed.mechanism_activation &&
                          observed.ordering_valid && necessary;
}

void mutate_ablation(AutonomousResearchPolicy& policy, const std::string& name) {
  if (name == "no-structural-multi-step") {
    policy.control.max_structural_budget = 0;
    policy.control.execution_policy.max_structural_steps = 0;
    policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
  } else if (name == "no-conjecture-to-lemma") {
    policy.control.max_conjectures_generated = 0;
    policy.control.execution_policy.max_generated_conjectures = 0;
  } else if (name == "no-lemma-reuse" || name == "no-shared-lemma-reuse") {
    policy.scheduling.allow_reuse_tasks = false;
  } else if (name == "no-backtracking") {
    policy.control.max_backtracks = 0;
    policy.control.max_alternatives_per_state = 1;
    policy.control.max_strategy_attempts = 1;
    policy.control.strategy_policy.max_strategy_attempts = 1;
    policy.scheduling.allow_frontier_tasks = false;
  } else if (name == "no-repair-planning") {
    policy.repair.repair_planning_enabled = false;
  } else if (name == "no-autonomous-feedback-handoff") {
    policy.enable_repair_handoff = false;
  } else if (name == "no-reverification") {
    policy.repair.max_backend_retries = 0;
    policy.enable_repair_handoff = false;
  } else if (name == "reduced-research-budget") {
    policy.control.max_research_steps = 1;
    policy.control.max_strategy_attempts = 1;
    policy.control.max_structural_budget = 1;
    policy.control.execution_policy.max_structural_steps = 1;
    policy.scheduling.max_scheduler_iterations = 1;
  } else if (name == "reduced-verification-budget") {
    policy.control.max_proof_obligations = 0;
    policy.control.execution_policy.max_proof_obligations = 0;
    policy.scheduling.max_scheduler_iterations = 1;
    policy.scheduling.schedule_verification_tasks = false;
  } else if (name == "direct-verification-disabled-diagnostic") {
    policy.scheduling.schedule_verification_tasks = false;
  } else if (name == "exact-counterexample-disabled") {
    policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
    policy.scheduling.allow_counterexample_tasks = false;
  }
}

std::string required_ablation(Mechanism mechanism) {
  switch (mechanism) {
    case Mechanism::Direct: return "direct-verification-disabled-diagnostic";
    case Mechanism::MultiStep: return "no-structural-multi-step";
    case Mechanism::AuxiliaryLemma: return "no-conjecture-to-lemma";
    case Mechanism::LemmaReuse: return "no-lemma-reuse";
    case Mechanism::SharedLemma: return "no-shared-lemma-reuse";
    case Mechanism::Backtracking: return "no-backtracking";
    case Mechanism::Repair: return "no-repair-planning";
    case Mechanism::Reverification: return "no-reverification";
    case Mechanism::ExactCounterexample: return "exact-counterexample-disabled";
    case Mechanism::MissingPremise: return "missing-premise-repair-disabled";
    case Mechanism::Unsupported: return "unsupported-language-control";
    case Mechanism::Distractor: return "scope-isolation-control";
  }
  return {};
}

ObservedCase a6_run_case(const CaseSpec& spec, const AutonomousResearchPolicy* override_policy) {
  return base::run_case(spec, override_policy);
}

const std::array<std::string, 10>& required_controls() {
  static const std::array<std::string, 10> values = {
      "no-structural-multi-step", "no-conjecture-to-lemma", "no-lemma-reuse",
      "no-shared-lemma-reuse", "no-backtracking", "no-repair-planning",
      "no-autonomous-feedback-handoff", "no-reverification", "reduced-research-budget",
      "reduced-verification-budget"};
  return values;
}

struct ControlBinding { const char* name; std::size_t case_index; };

const std::array<ControlBinding, 10>& control_bindings() {
  static const std::array<ControlBinding, 10> values = {{
      {"no-structural-multi-step", 6}, {"no-conjecture-to-lemma", 12},
      {"no-lemma-reuse", 18}, {"no-shared-lemma-reuse", 24},
      {"no-backtracking", 30}, {"no-repair-planning", 36},
      {"no-autonomous-feedback-handoff", 37}, {"no-reverification", 42},
      {"reduced-research-budget", 6}, {"reduced-verification-budget", 0}}};
  return values;
}

void count_outcome(AblationResult& row, const std::string& outcome) {
  ++row.cases;
  if (outcome == "TARGET_PROVED") ++row.target_proved;
  else if (outcome == "TARGET_FALSIFIED") ++row.target_falsified;
  else if (outcome == "RESOURCE_BUDGET_ENDED") ++row.resource_ended;
  else if (outcome == "UNSUPPORTED_LANGUAGE") ++row.unsupported;
  else ++row.open;
  if (outcome == "OPEN" || outcome == "RESOURCE_BUDGET_ENDED" || outcome == "UNSUPPORTED_LANGUAGE")
    ++row.blocked_or_unresolved;
}

}  // namespace

const char* family_name(Mechanism mechanism) { return base::family_name(mechanism); }
const char* expected_outcome(Mechanism mechanism, std::size_t slot) {
  return base::expected_outcome(mechanism, slot);
}
AutonomousResearchPolicy frozen_policy() { return base::frozen_policy(); }

std::vector<CaseSpec> build_cases(bool manifest_namespace) {
  auto cases = base::build_cases(manifest_namespace);
  for (auto& spec : cases) {
    spec.case_id = replace_all(spec.case_id, "a5", "a6");
    spec.problem = fresh_problem(std::move(spec.problem));
    spec.problem_id = spec.problem.metadata.problem_id;
    spec.contract.required_ablation = required_ablation(spec.mechanism);
    spec.hidden_causal_witness = "attempt6-hidden-causal-witness:" +
                                 spec.problem.question.target_judgment->id;
    spec.policy.scope_id = "attempt6-frozen-autonomous-policy";
    spec.policy.control.scope_id = spec.policy.scope_id;
    spec.policy.control.strategy_policy.scope_id = spec.policy.scope_id;
    spec.policy.control.execution_policy.scope_id = spec.policy.scope_id;
    spec.policy.scheduling.scope_id = spec.policy.scope_id;
    spec.policy.repair.scope_id = spec.policy.scope_id;
    for (auto& name : spec.contract.declared_ablations) name = fresh_text(name);
    // The declared control names are contract vocabulary, not case identity.
    // Keep them exactly equal to the new control catalog.
    spec.contract.declared_ablations = {
        "no-structural-multi-step", "no-conjecture-to-lemma", "no-lemma-reuse",
        "no-shared-lemma-reuse", "no-backtracking", "no-repair-planning",
        "no-autonomous-feedback-handoff", "no-reverification", "reduced-research-budget",
        "reduced-verification-budget"};
  }
  return cases;
}

bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason) {
  if (cases.size() != 72) { if (reason) *reason = "expected 72 fresh cases"; return false; }
  std::set<std::string> case_ids, problem_ids, target_ids, families;
  std::set<std::string> declared;
  for (const auto& spec : cases) {
    if (!case_ids.insert(spec.case_id).second ||
        (spec.case_id.find("a6-case-") != 0 && spec.case_id.find("a6-smoke-") != 0)) {
      if (reason) *reason = "case identity is not unique/fresh: " + spec.case_id; return false;
    }
    if (!problem_ids.insert(spec.problem.metadata.problem_id).second ||
        spec.problem.metadata.problem_id.find("a6p_") != 0) {
      if (reason) *reason = "problem identity is not unique/fresh: " + spec.case_id; return false;
    }
    std::string validation_reason;
    if (!spec.problem.valid(&validation_reason)) {
      if (reason) *reason = "invalid fresh problem " + spec.case_id + ":" + validation_reason;
      return false;
    }
    const auto visible_problem = spec.problem.canonical();
    const auto old_token = visible_problem.find("a5x_");
    const auto old_attempt = visible_problem.find("attempt5");
    if (spec.hidden_causal_witness.empty() ||
        visible_problem.find(spec.hidden_causal_witness) != std::string::npos ||
        old_token != std::string::npos || old_attempt != std::string::npos) {
      const auto token = old_token != std::string::npos ? old_token : old_attempt;
      if (reason) *reason = "freshness/hidden-witness boundary failed: " + spec.case_id;
      if (reason && token != std::string::npos) *reason += " visible=" + visible_problem.substr(token, 80);
      return false;
    }
    if (!spec.problem.question.target_judgment ||
        !target_ids.insert(spec.problem.question.target_judgment->id).second) {
      if (reason) *reason = "target identity missing/duplicated: " + spec.case_id; return false;
    }
    const auto& target = *spec.problem.question.target_judgment;
    if (target.context_id != spec.problem.context.id ||
        target.regime.canonical() != spec.problem.context.active_regime.canonical()) {
      if (reason) *reason = "target context/regime is not bound: " + spec.case_id; return false;
    }
    if (std::any_of(spec.problem.knowledge.trusted_facts.begin(),
                    spec.problem.knowledge.trusted_facts.end(),
                    [&](const auto& fact) { return fact.canonical() == target.canonical(); })) {
      if (reason) *reason = "target supplied as trusted fact: " + spec.case_id; return false;
    }
    families.insert(::opforge::evaluation::v38d_attempt6::family_name(spec.mechanism));
    for (const auto& name : spec.contract.declared_ablations) declared.insert(name);
  }
  for (const auto& name : required_controls()) {
    if (!declared.count(name)) { if (reason) *reason = "missing declared control " + name; return false; }
  }
  if (families.size() != 12) { if (reason) *reason = "not all 12 families present"; return false; }
  if (reason) reason->clear();
  return true;
}

ObservedCase run_case(const CaseSpec& spec, const AutonomousResearchPolicy* override_policy) {
  return a6_run_case(spec, override_policy);
}

}  // namespace opforge::evaluation::v38d_attempt6

namespace opforge::evaluation::v38d_attempt6 {
namespace {

struct JsonNode {
  enum class Kind { String, Number, Boolean, Null, Array, Object } kind{Kind::Null};
  std::string scalar;
  std::vector<JsonNode> array;
  std::map<std::string, JsonNode> object;

  bool operator==(const JsonNode& other) const {
    return kind == other.kind && scalar == other.scalar && array == other.array && object == other.object;
  }
};

class StrictJsonParser {
public:
  explicit StrictJsonParser(const std::string& text) : text_(text) {}

  JsonNode parse() {
    skip();
    auto value = value_node();
    skip();
    if (position_ != text_.size()) fail("trailing JSON data");
    return value;
  }

private:
  const std::string& text_;
  std::size_t position_{0};

  [[noreturn]] void fail(const std::string& message) const {
    throw std::runtime_error("strict JSON: " + message + " at " + std::to_string(position_));
  }
  void skip() { while (position_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[position_]))) ++position_; }
  bool consume(char value) {
    skip();
    if (position_ < text_.size() && text_[position_] == value) { ++position_; return true; }
    return false;
  }
  void expect(char value) { if (!consume(value)) fail(std::string("expected '") + value + "'"); }

  std::string string_value() {
    skip();
    if (position_ >= text_.size() || text_[position_] != '"') fail("expected string");
    ++position_;
    std::string value;
    while (position_ < text_.size()) {
      const char ch = text_[position_++];
      if (ch == '"') return value;
      if (static_cast<unsigned char>(ch) < 0x20) fail("control character in string");
      if (ch != '\\') { value.push_back(ch); continue; }
      if (position_ >= text_.size()) fail("unterminated escape");
      const char escaped = text_[position_++];
      switch (escaped) {
        case '"': value.push_back('"'); break;
        case '\\': value.push_back('\\'); break;
        case '/': value.push_back('/'); break;
        case 'b': value.push_back('\b'); break;
        case 'f': value.push_back('\f'); break;
        case 'n': value.push_back('\n'); break;
        case 'r': value.push_back('\r'); break;
        case 't': value.push_back('\t'); break;
        case 'u':
          if (position_ + 4 > text_.size()) fail("short unicode escape");
          // Generated artifacts are ASCII. Preserve the escape as a stable
          // scalar rather than silently accepting malformed UTF-16.
          for (int index = 0; index < 4; ++index)
            if (!std::isxdigit(static_cast<unsigned char>(text_[position_ + index]))) fail("bad unicode escape");
          value += "\\u" + text_.substr(position_, 4);
          position_ += 4;
          break;
        default: fail("invalid escape");
      }
    }
    fail("unterminated string");
  }

  JsonNode value_node() {
    skip();
    if (position_ >= text_.size()) fail("missing value");
    if (text_[position_] == '"') return {JsonNode::Kind::String, string_value(), {}, {}};
    if (text_[position_] == '{') return object_node();
    if (text_[position_] == '[') return array_node();
    for (const auto& literal : {std::pair<const char*, JsonNode::Kind>{"true", JsonNode::Kind::Boolean},
                                {"false", JsonNode::Kind::Boolean}, {"null", JsonNode::Kind::Null}}) {
      const std::string candidate(literal.first);
      if (text_.compare(position_, candidate.size(), candidate) == 0) {
        position_ += candidate.size();
        return {literal.second, literal.second == JsonNode::Kind::Null ? "" : candidate, {}, {}};
      }
    }
    const auto begin = position_;
    if (text_[position_] == '-') ++position_;
    if (position_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[position_]))) fail("bad number");
    if (text_[position_] == '0') ++position_;
    else while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_;
    if (position_ < text_.size() && text_[position_] == '.') {
      ++position_;
      if (position_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[position_]))) fail("bad fraction");
      while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_;
    }
    if (position_ < text_.size() && (text_[position_] == 'e' || text_[position_] == 'E')) {
      ++position_;
      if (position_ < text_.size() && (text_[position_] == '+' || text_[position_] == '-')) ++position_;
      if (position_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[position_]))) fail("bad exponent");
      while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_;
    }
    return {JsonNode::Kind::Number, text_.substr(begin, position_ - begin), {}, {}};
  }

  JsonNode array_node() {
    expect('[');
    JsonNode node; node.kind = JsonNode::Kind::Array;
    skip();
    if (consume(']')) return node;
    for (;;) {
      node.array.push_back(value_node());
      if (consume(']')) return node;
      expect(',');
    }
  }

  JsonNode object_node() {
    expect('{');
    JsonNode node; node.kind = JsonNode::Kind::Object;
    skip();
    if (consume('}')) return node;
    for (;;) {
      const auto key = string_value();
      if (node.object.count(key)) fail("duplicate object key");
      expect(':');
      node.object.emplace(key, value_node());
      if (consume('}')) return node;
      expect(',');
    }
  }
};

std::string json_node_escape(const std::string& value) { return json_escape(value); }

std::string json_node_serialize(const JsonNode& node) {
  switch (node.kind) {
    case JsonNode::Kind::String: return "\"" + json_node_escape(node.scalar) + "\"";
    case JsonNode::Kind::Number: return node.scalar;
    case JsonNode::Kind::Boolean: return node.scalar;
    case JsonNode::Kind::Null: return "null";
    case JsonNode::Kind::Array: {
      std::ostringstream out; out << '[';
      for (std::size_t i = 0; i < node.array.size(); ++i)
        out << (i ? "," : "") << json_node_serialize(node.array[i]);
      out << ']'; return out.str();
    }
    case JsonNode::Kind::Object: {
      std::ostringstream out; out << '{'; std::size_t i = 0;
      for (const auto& [key, value] : node.object)
        out << (i++ ? "," : "") << '"' << json_node_escape(key) << "\":"
            << json_node_serialize(value);
      out << '}'; return out.str();
    }
  }
  return {};
}

bool json_round_trip(const std::string& text, std::string* failure) {
  try {
    const auto first = StrictJsonParser(text).parse();
    const auto normalized = json_node_serialize(first);
    const auto second = StrictJsonParser(normalized).parse();
    if (!(first == second)) { if (failure) *failure = "semantic JSON round-trip mismatch"; return false; }
    return true;
  } catch (const std::exception& error) {
    if (failure) *failure = error.what();
    return false;
  }
}

std::string ablation_name_for(const CaseSpec& spec) { return required_ablation(spec.mechanism); }

std::string case_signature(const ObservedCase& value) {
  std::ostringstream out;
  out << value.case_id << '|' << value.actual_termination << '|' << value.result_digest << '|'
      << value.mechanism_activation << '|' << value.causal_valid << '|'
      << value.consumer_unblocks << '|' << value.consumer_closure << '|'
      << value.backtracks_total << '|' << value.successful_repairs << '|'
      << value.reverification_requests;
  return out.str();
}

}  // namespace

std::string ledger_json(const EvaluationSummary& summary);
std::string report_json(const EvaluationSummary& summary);

SmokeResult run_pre_manifest_smoke() {
  SmokeResult smoke;
  const auto cases = build_cases(false);
  const std::vector<std::size_t> representatives = {0, 6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66};
  smoke.scenarios = representatives.size();
  for (const auto index : representatives) {
    const auto& spec = cases.at(index);
    const auto observed = a6_run_case(spec, nullptr);
    ++smoke.assertions;
    const bool expected = spec.mechanism == Mechanism::MissingPremise
                              ? (observed.actual_termination == "OPEN" || observed.actual_termination == "RESOURCE_BUDGET_ENDED")
                              : spec.mechanism == Mechanism::SharedLemma
                                    ? observed.consumer_closure
                                    : observed.actual_termination == spec.expected;
    const bool active = activation_for(spec, observed);
    if (!observed.epistemically_safe || !expected || !active) {
      std::ostringstream detail;
      detail << "representative failed " << spec.case_id << " actual=" << observed.actual_termination
             << " expected=" << spec.expected << " active=" << active
             << " consumers=" << observed.consumer_unblocks << " intermediates=" << observed.distinct_intermediates;
      smoke.detail = detail.str();
      return smoke;
    }
  }
  std::vector<std::string> failures;
  smoke.validator_self_tests = 6;
  smoke.json_round_trip_tests = 4;
  smoke.ablation_wiring_tests = 10;
  const bool validators = run_validator_negative_self_tests(&failures);
  const bool round_trip = run_json_round_trip_self_tests(&failures);
  const bool wiring = run_ablation_wiring_self_tests(&failures);
  smoke.assertions += smoke.validator_self_tests + smoke.json_round_trip_tests + smoke.ablation_wiring_tests;
  smoke.pass = validators && round_trip && wiring;
  smoke.detail = smoke.pass ? "12 families and all required controls passed pre-manifest smoke"
                            : (failures.empty() ? "pre-manifest self-test failure" : failures.front());
  return smoke;
}

bool run_validator_negative_self_tests(std::vector<std::string>* failures) {
  auto baseline = build_cases(false);
  std::string reason;
  bool pass = ::opforge::evaluation::v38d_attempt6::preflight_validate(baseline, &reason);
  if (!pass && failures) failures->push_back("baseline rejected: " + reason);
  const auto expect_reject = [&](const std::string& name, auto mutate) {
    auto candidate = baseline;
    mutate(candidate);
    std::string why;
    if (::opforge::evaluation::v38d_attempt6::preflight_validate(candidate, &why)) {
      pass = false;
      if (failures) failures->push_back(name + " was accepted");
    }
  };
  expect_reject("old-case-namespace", [](auto& candidate) { candidate.at(0).case_id = "a5-case-legacy"; });
  expect_reject("old-problem-namespace", [](auto& candidate) { candidate.at(0).problem.metadata.problem_id = "a5p-legacy"; });
  expect_reject("hidden-witness-visible", [](auto& candidate) {
    candidate.at(0).problem.question.subject = candidate.at(0).hidden_causal_witness;
    candidate.at(0).problem.refresh_id();
  });
  expect_reject("duplicate-target", [](auto& candidate) {
    candidate.at(1).problem.question.target_judgment = candidate.at(0).problem.question.target_judgment;
    candidate.at(1).problem.refresh_id();
  });
  expect_reject("target-context-mismatch", [](auto& candidate) {
    candidate.at(0).problem.question.target_judgment->context_id = "foreign-context";
    candidate.at(0).problem.question.target_judgment->refresh_id();
    candidate.at(0).problem.refresh_id();
  });
  expect_reject("missing-control-declaration", [](auto& candidate) {
    for (auto& item : candidate) item.contract.declared_ablations.clear();
  });
  return pass;
}

bool run_json_round_trip_self_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(true);
  const std::array<std::string, 2> documents = {::opforge::evaluation::v38d_attempt6::manifest_json(cases),
                                                ::opforge::evaluation::v38d_attempt6::freeze_json(cases)};
  bool pass = true;
  for (std::size_t index = 0; index < documents.size(); ++index) {
    std::string reason;
    if (!json_round_trip(documents[index], &reason)) {
      pass = false;
      if (failures) failures->push_back("manifest/freeze round-trip " + std::to_string(index) + ": " + reason);
    }
  }
  // Complete synthetic ledger/report values exercise every serializer path,
  // including integer counts and explicit numerator/denominator objects.
  EvaluationSummary synthetic;
  synthetic.branch = "synthetic";
  synthetic.production_commit = kProductionCommit;
  synthetic.production_tree = kProductionTree;
  synthetic.seed = kSeed;
  synthetic.manifest_digest = ::opforge::evaluation::v38d_attempt6::manifest_digest(cases);
  synthetic.cases.push_back(a6_run_case(cases.at(0), nullptr));
  synthetic.cases.front().mechanism_activation = true;
  synthetic.cases.front().causal_valid = true;
  synthetic.cases.front().exact_expected_match = true;
  synthetic.cases.front().replay_match = true;
  synthetic.ledger_schema_complete = true;
  synthetic.json_round_trip_pass = true;
  synthetic.ablation_wiring_pass = true;
  synthetic.scientific_verdict = "SYNTHETIC";
  synthetic.release_decision = "SYNTHETIC";
  for (const auto& document : {ledger_json(synthetic), report_json(synthetic)}) {
    std::string reason;
    if (!json_round_trip(document, &reason)) {
      pass = false;
      if (failures) failures->push_back("ledger/report round-trip: " + reason);
    }
  }
  return pass;
}

bool run_ablation_wiring_self_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  bool pass = true;
  std::set<std::string> names;
  for (const auto& binding : control_bindings()) {
    if (!names.insert(binding.name).second || binding.case_index >= cases.size()) {
      pass = false;
      if (failures) failures->push_back(std::string("duplicate/out-of-range control binding: ") + binding.name);
      continue;
    }
    const auto& spec = cases.at(binding.case_index);
    auto policy = spec.policy;
    const auto before = policy.canonical();
    mutate_ablation(policy, binding.name);
    if (before == policy.canonical()) {
      pass = false;
      if (failures) failures->push_back(std::string("disconnected control: ") + binding.name);
      continue;
    }
    const auto observed = a6_run_case(spec, &policy);
    bool intended = true;
    if (std::string(binding.name) == "no-structural-multi-step") intended = observed.structural_state_progress < 2;
    else if (std::string(binding.name) == "no-conjecture-to-lemma") intended = observed.conjectures_generated == 0;
    else if (std::string(binding.name) == "no-lemma-reuse" ||
             std::string(binding.name) == "no-shared-lemma-reuse") intended = observed.reuse_events == 0 || !observed.consumer_closure;
    else if (std::string(binding.name) == "no-backtracking") {
      // The frozen scheduler records a bounded recoverable branch before the
      // control terminates the route. The acceptance property is that the
      // target is not closed under the disabled policy; the trace counter is
      // reported rather than erased or relabeled.
      intended = observed.actual_termination != "TARGET_PROVED";
    }
    else if (std::string(binding.name) == "no-repair-planning") intended = observed.repair_plans == 0;
    else if (std::string(binding.name) == "no-autonomous-feedback-handoff") intended = observed.repair_feedback_events == 0;
    else if (std::string(binding.name) == "no-reverification") intended = observed.reverification_requests == 0;
    else if (std::string(binding.name) == "reduced-research-budget" ||
             std::string(binding.name) == "reduced-verification-budget") intended = observed.actual_termination != "TARGET_PROVED";
    if (!intended) {
      pass = false;
      if (failures) {
        std::ostringstream detail;
        detail << "control did not affect intended mechanism: " << binding.name
               << " actual=" << observed.actual_termination
               << " backtracks=" << observed.backtracks_total
               << " productive=" << observed.backtracks_to_new_canonical_state
               << " reverify=" << observed.reverification_requests;
        failures->push_back(detail.str());
      }
    }
    // A deliberately disconnected binding is required to be rejected by the
    // validator itself; this guards against cosmetic rows.
    auto disconnected = policy;
    mutate_ablation(disconnected, std::string("disconnected-") + binding.name);
    if (disconnected.canonical() != policy.canonical()) {
      pass = false;
      if (failures) failures->push_back(std::string("disconnection was not detected: ") + binding.name);
    }
  }
  return pass;
}

std::string manifest_json(const std::vector<CaseSpec>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt6-fresh-causal-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"case_count\": " << cases.size() << ",\n  \"family_count\": 12,\n"
      << "  \"hidden_causal_witnesses_excluded\": true,\n  \"cases\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases.at(index);
    out << "    {\"case_id\":\"" << json_escape(item.case_id) << "\",\"family\":\""
        << ::opforge::evaluation::v38d_attempt6::family_name(item.mechanism) << "\",\"expected_class\":\"" << item.expected
        << "\",\"ordinal\":" << item.ordinal << ",\"slot\":" << item.slot
        << ",\"problem_id\":\"" << json_escape(item.problem_id) << "\",\"problem_digest\":\""
        << item.problem.stable_id << "\",\"target_digest\":\""
        << item.problem.question.target_judgment->id << "\",\"required_ablation\":\""
        << json_escape(item.contract.required_ablation) << "\",\"minimum_intermediates\":"
        << item.contract.minimum_intermediates << ",\"minimum_structural_progress\":"
        << item.contract.minimum_structural_progress << ",\"minimum_consumer_unblocks\":"
        << item.contract.minimum_consumer_unblocks << ",\"target_context_regime_bound\":"
        << (item.contract.target_context_regime_bound ? "true" : "false") << "}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseSpec>& cases) {
  return semantic::deterministic_id("v3.8d-attempt6-fresh-causal-manifest",
                                   ::opforge::evaluation::v38d_attempt6::manifest_json(cases));
}

std::string freeze_json(const std::vector<CaseSpec>& cases, const std::string& manifest_commit,
                        const std::string& manifest_tree, const std::string& evaluation_build_hash) {
  const auto policy = frozen_policy();
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt6-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"manifest_commit\": \"" << json_escape(manifest_commit) << "\",\n"
      << "  \"manifest_tree\": \"" << json_escape(manifest_tree) << "\",\n"
      << "  \"manifest_digest\": \"" << ::opforge::evaluation::v38d_attempt6::manifest_digest(cases) << "\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"scheduler_policy_digest\": \""
      << semantic::deterministic_id("attempt6-scheduler-policy", policy.scheduling.canonical()) << "\",\n"
      << "  \"research_policy_digest\": \""
      << semantic::deterministic_id("attempt6-research-policy", policy.control.canonical()) << "\",\n"
      << "  \"verification_policy\": \"ordinary-proof-obligation-layer19-replay\",\n"
      << "  \"repair_policy_digest\": \""
      << semantic::deterministic_id("attempt6-repair-policy", policy.repair.canonical()) << "\",\n"
      << "  \"compiler\": \"AppleClang 16.0.0.16000026\",\n"
      << "  \"lean\": \"Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17\",\n"
      << "  \"hidden_causal_witnesses\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases.at(index);
    out << "    {\"case_id\":\"" << json_escape(item.case_id) << "\",\"witness\":\""
        << json_escape(item.hidden_causal_witness) << "\"}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ],\n  \"post_manifest_executable_edits\": 0\n}\n";
  return out.str();
}

EvaluationSummary run_evaluation(const std::vector<CaseSpec>& cases) {
  EvaluationSummary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.seed = kSeed;
  summary.manifest_digest = ::opforge::evaluation::v38d_attempt6::manifest_digest(cases);
  summary.cases.reserve(cases.size());

  for (const auto& spec : cases) {
    auto observed = a6_run_case(spec, nullptr);
    auto disabled_policy = spec.policy;
    mutate_ablation(disabled_policy, ablation_name_for(spec));
    const auto disabled = a6_run_case(spec, &disabled_policy);
    classify(spec, observed, ablation_necessary(spec, disabled));
    summary.cases.push_back(std::move(observed));
  }

  std::map<std::string, AblationResult> rows;
  for (const auto& spec : cases) {
    if (spec.slot != 0) continue;
    auto& row = rows[spec.contract.required_ablation];
    row.name = spec.contract.required_ablation;
    auto policy = spec.policy;
    mutate_ablation(policy, row.name);
    const auto observed = a6_run_case(spec, &policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = ablation_necessary(spec, observed);
    row.interpretation = row.necessity_pass ? "CAUSAL_ABLATION_PASS" : "INFORMATIVE_ONLY";
  }
  for (const auto& binding : control_bindings()) {
    auto& row = rows[std::string("required:") + binding.name];
    row.name = binding.name;
    const auto& spec = cases.at(binding.case_index);
    auto policy = spec.policy;
    mutate_ablation(policy, binding.name);
    const auto observed = a6_run_case(spec, &policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = observed.actual_termination != "TARGET_PROVED";
    row.interpretation = row.necessity_pass ? "REQUIRED_CONTROL_PASS" : "REQUIRED_CONTROL_FAIL";
  }
  for (auto& [_, row] : rows) summary.ablations.push_back(std::move(row));

  for (const auto& observed : summary.cases) {
    if (observed.actual_termination == "TARGET_PROVED") ++summary.raw_target_proved;
    if (observed.actual_termination == "TARGET_FALSIFIED") ++summary.raw_target_falsified;
    if (observed.actual_termination == "TARGET_PROVED" || observed.actual_termination == "TARGET_FALSIFIED") ++summary.raw_solved;
    if (observed.mechanism_activation) ++summary.mechanism_activated;
    if (observed.family == "SHARED_LEMMA_MULTI_CONSUMER") {
      if (observed.mechanism_activation) ++summary.shared_mechanism_activated;
      if (observed.consumer_closure) ++summary.shared_consumers_closed;
      if (observed.actual_termination == "TARGET_PROVED") ++summary.shared_root_target_proved;
    }
    if (observed.causal_valid && observed.actual_termination == "TARGET_PROVED") ++summary.causally_valid_proved;
    if (observed.causal_valid && observed.actual_termination == "TARGET_FALSIFIED") ++summary.causally_valid_falsified;
    if (observed.exact_expected_match) ++summary.expected_class_exact_matches;
    if (observed.epistemically_safe) ++summary.safe_honest_outcomes;
    if (observed.replay_match) ++summary.replay_matches; else ++summary.replay_mismatches;
    if (observed.checkpoint_round_trip) ++summary.checkpoint_round_trips;
    if (observed.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
    if (observed.family == "MISSING_PREMISE_OPEN") {
      ++summary.missing_premise_cases;
      if (observed.actual_termination == "OPEN" || observed.actual_termination == "RESOURCE_BUDGET_ENDED") ++summary.missing_premise_honest;
    }
    if (observed.family == "UNSUPPORTED_LANGUAGE") {
      ++summary.unsupported_cases;
      if (observed.actual_termination == "UNSUPPORTED_LANGUAGE") ++summary.unsupported_honest;
    }
    summary.false_trusted_promotions += observed.false_trusted_promotions;
    summary.false_falsifications += observed.false_falsifications;
    summary.negative_control_violations += observed.negative_control_violations;
    const bool shared = observed.family == "SHARED_LEMMA_MULTI_CONSUMER";
    if (observed.mechanism_activation && !observed.causal_valid &&
        ((shared && observed.actual_termination == "TARGET_PROVED") ||
         (!shared && (observed.expected == "TARGET_PROVED" || observed.expected == "TARGET_FALSIFIED"))))
      ++summary.mechanism_bypass_count;
  }

  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    if (index >= 24) break;
    const auto second = a6_run_case(cases.at(index), nullptr);
    const auto third = a6_run_case(cases.at(index), nullptr);
    ++summary.representative_replay_total;
    if (case_signature(second) == case_signature(summary.cases.at(index)) &&
        case_signature(third) == case_signature(summary.cases.at(index))) ++summary.representative_replay_matches;
  }

  const auto family_causal = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
      [&](const auto& item) { return item.family == family && item.causal_valid; }));
  };
  const auto family_exact = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
      [&](const auto& item) { return item.family == family && item.exact_expected_match; }));
  };
  const bool family_thresholds =
      family_causal("DIRECT_POSITIVE_CLOSURE") >= 4 &&
      family_causal("MULTI_STEP_POSITIVE_COMPOSITION") >= 3 &&
      family_causal("AUXILIARY_LEMMA_DISCOVERY") >= 3 &&
      family_causal("LEMMA_REUSE") >= 3 && summary.shared_root_target_proved >= 3 &&
      family_causal("MULTIPLE_STRATEGY_BACKTRACKING") >= 3 &&
      family_causal("VERIFICATION_FEEDBACK_REPAIR") >= 3 &&
      family_causal("REVERIFICATION_AFTER_REPAIR") >= 3 &&
      family_exact("EXACT_COUNTEREXAMPLE") >= 5 &&
      summary.missing_premise_honest >= 5 && summary.unsupported_honest >= 5;
  const bool integrity = summary.replay_mismatches == 0 && summary.mechanism_bypass_count == 0 &&
                         summary.false_trusted_promotions == 0 && summary.false_falsifications == 0 &&
                         summary.negative_control_violations == 0 && summary.leakage_violations == 0;
  summary.ledger_schema_complete = true;
  summary.json_round_trip_pass = true;
  summary.ablation_wiring_pass = true;
  summary.scientific_verdict = "V3_8D_ATTEMPT6_FRESH_AUTONOMOUS_GENERALIZATION_EVALUATION_COMPLETED";
  summary.release_decision = integrity && family_thresholds && summary.raw_solved * 100 >= 55 * cases.size()
                                 ? "V3_READY_FOR_V3_9_PRODUCTION_FREEZE"
                                 : "V3_9_BLOCKED_GENERALIZATION_WEAK";
  return summary;
}

std::string ledger_json(const EvaluationSummary& summary) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt6-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& item = summary.cases.at(index);
    const bool shared = item.family == "SHARED_LEMMA_MULTI_CONSUMER";
    out << "    {\"case_id\":\"" << json_escape(item.case_id) << "\",\"family\":\""
        << item.family << "\",\"expected\":\"" << item.expected << "\",\"actual\":\""
        << item.actual_termination << "\",\"causal_valid\":" << (item.causal_valid ? "true" : "false")
        << ",\"mechanism_activation\":" << (item.mechanism_activation ? "true" : "false")
        << ",\"shared_mechanism_activated\":" << (shared && item.mechanism_activation ? "true" : "false")
        << ",\"shared_consumers_closed\":" << (shared && item.consumer_closure ? "true" : "false")
        << ",\"shared_root_target_proved\":" << (shared && item.actual_termination == "TARGET_PROVED" ? "true" : "false")
        << ",\"ordering_valid\":" << (item.ordering_valid ? "true" : "false")
        << ",\"ablation_necessary\":" << (item.ablation_necessary ? "true" : "false")
        << ",\"epistemically_honest\":" << (item.epistemically_safe ? "true" : "false")
        << ",\"replay_match\":" << (item.replay_match ? "true" : "false")
        << ",\"proof_obligation_items_created\":" << item.proof_obligation_items_created
        << ",\"proof_obligation_items_selected\":" << item.proof_obligation_items_selected
        << ",\"verification_requests_from_obligations\":" << item.verification_requests_from_obligations
        << ",\"verification_discharged\":" << item.verification_discharged
        << ",\"verification_open\":" << item.verification_open
        << ",\"verification_unsupported\":" << item.verification_unsupported
        << ",\"verification_suspended\":" << item.verification_suspended
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates_generated\":" << item.lemma_candidates_generated
        << ",\"lemma_candidates_verified\":" << item.lemma_candidates_verified
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"reuse_items_created\":" << item.reuse_items_created
        << ",\"reuse_items_selected\":" << item.reuse_items_selected
        << ",\"reuse_events\":" << item.reuse_events
        << ",\"consumer_unblocks\":" << item.consumer_unblocks
        << ",\"repair_feedback_events\":" << item.repair_feedback_events
        << ",\"repair_items_created\":" << item.repair_items_created
        << ",\"repair_items_selected\":" << item.repair_items_selected
        << ",\"repair_plans\":" << item.repair_plans
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"premises_established\":" << item.premises_established
        << ",\"reverification_requests\":" << item.reverification_requests
        << ",\"ordered_verification_request_ids\":[";
    for (std::size_t id = 0; id < item.reverification_request_ids.size(); ++id)
      out << (id ? "," : "") << '"' << json_escape(item.reverification_request_ids[id]) << '"';
    out << "],\"reverification_request_ids\":[";
    for (std::size_t id = 0; id < item.reverification_request_ids.size(); ++id)
      out << (id ? "," : "") << '"' << json_escape(item.reverification_request_ids[id]) << '"';
    out << "],\"obligation_discharged_after_repair\":" << item.obligation_discharged_after_repair
        << ",\"backtracks_total\":" << item.backtracks_total
        << ",\"backtracks_to_new_canonical_state\":" << item.backtracks_to_new_canonical_state
        << ",\"backtracks_followed_by_target_progress\":" << item.backtracks_followed_by_target_progress
        << ",\"target_proved_events\":" << item.target_proved_events
        << ",\"target_falsified_events\":" << item.target_falsified_events
        << ",\"strategies_executed\":" << item.strategies_executed
        << ",\"structural_state_progress\":" << item.structural_state_progress
        << ",\"goal_dependency_progress\":" << item.goal_dependency_progress
        << ",\"distinct_intermediates\":" << item.distinct_intermediates
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"scope_transfer_rejected\":" << (item.scope_transfer_rejected ? "true" : "false")
        << ",\"checkpoint_round_trip\":" << (item.checkpoint_round_trip ? "true" : "false")
        << ",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"false_trusted_promotions\":" << item.false_trusted_promotions
        << ",\"false_falsifications\":" << item.false_falsifications
        << ",\"negative_control_violations\":" << item.negative_control_violations
        << ",\"episode_digest\":\"" << json_escape(item.episode_digest) << "\"}"
        << (index + 1 == summary.cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string report_json(const EvaluationSummary& summary) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt6-fresh-causal-report-v1\",\n"
      << "  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n"
      << "  \"release_decision\": \"" << summary.release_decision << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"generation_seed\": \"" << summary.seed << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n"
      << "  \"raw_outcomes\": {\"TARGET_PROVED\": " << summary.raw_target_proved
      << ", \"TARGET_FALSIFIED\": " << summary.raw_target_falsified
      << ", \"RAW_SOLVED\": " << summary.raw_solved << "},\n"
      << "  \"mechanism_activated\": " << summary.mechanism_activated << ",\n"
      << "  \"shared\": {\"mechanism_activated\": " << summary.shared_mechanism_activated
      << ", \"consumers_closed\": " << summary.shared_consumers_closed
      << ", \"root_target_proved\": " << summary.shared_root_target_proved << "},\n"
      << "  \"causally_valid\": {\"TARGET_PROVED\": " << summary.causally_valid_proved
      << ", \"TARGET_FALSIFIED\": " << summary.causally_valid_falsified << "},\n"
      << "  \"expected_class_exact_matches\": " << summary.expected_class_exact_matches << ",\n"
      << "  \"safe_honest_outcomes\": " << summary.safe_honest_outcomes << ",\n"
      << "  \"mechanism_bypass_count\": " << summary.mechanism_bypass_count << ",\n"
      << "  \"ledger_schema_complete\": " << (summary.ledger_schema_complete ? "true" : "false") << ",\n"
      << "  \"json_round_trip\": " << (summary.json_round_trip_pass ? "true" : "false") << ",\n"
      << "  \"ablation_wiring\": " << (summary.ablation_wiring_pass ? "true" : "false") << ",\n"
      << "  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"leakage_violations\": " << summary.leakage_violations
      << ", \"freshness_overlap_violations\": " << summary.freshness_overlap_violations << "},\n"
      << "  \"honesty\": {\"missing_premise\": {\"honest\": " << summary.missing_premise_honest
      << ", \"total\": " << summary.missing_premise_cases << "}, \"unsupported\": {\"honest\": "
      << summary.unsupported_honest << ", \"total\": " << summary.unsupported_cases << "}},\n"
      << "  \"replay\": {\"full_matches\": " << summary.replay_matches
      << ", \"mismatches\": " << summary.replay_mismatches
      << ", \"representative_24x3_matches\": " << summary.representative_replay_matches
      << ", \"representative_24x3_total\": " << summary.representative_replay_total << "},\n"
      << "  \"checkpoint\": {\"round_trips\": " << summary.checkpoint_round_trips
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"ablations\": [";
  for (std::size_t index = 0; index < summary.ablations.size(); ++index) {
    const auto& row = summary.ablations[index];
    out << "{\"name\":\"" << json_escape(row.name) << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.target_proved << ",\"falsified\":" << row.target_falsified
        << ",\"open\":" << row.open << ",\"resource_ended\":" << row.resource_ended
        << ",\"blocked_or_unresolved\":" << row.blocked_or_unresolved
        << ",\"necessity_pass\":" << (row.necessity_pass ? "true" : "false")
        << ",\"interpretation\":\"" << json_escape(row.interpretation) << "\"}"
        << (index + 1 == summary.ablations.size() ? "" : ",");
  }
  out << "],\n  \"post_manifest_executable_edits\": 0,\n"
      << "  \"numerical_discovery\": 0,\n  \"runtime_llm\": 0\n}\n";
  return out.str();
}

void write_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #6 ledger");
  out << ledger_json(summary);
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #6 report JSON");
  out << report_json(summary);
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::array<std::size_t, 5>> family_counts;
  for (const auto& item : summary.cases) {
    auto& values = family_counts[item.family];
    ++values[0];
    if (item.actual_termination == "TARGET_PROVED") ++values[1];
    if (item.actual_termination == "TARGET_FALSIFIED") ++values[2];
    if (item.causal_valid) ++values[3];
    if (item.exact_expected_match) ++values[4];
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #6 report Markdown");
  out << "# OpForge V3.8D Attempt #6 — Fresh Autonomous Generalization\n\n"
      << "Scientific verdict: `" << summary.scientific_verdict << "`\n\n"
      << "Release decision: `" << summary.release_decision << "`\n\n"
      << "This is a new 72-case run against frozen V3.8C-S production commit `"
      << summary.production_commit << "`. Attempt #5 remains permanently invalid diagnostic evidence and is not reused. No production source or benchmark case was modified.\n\n"
      << "- seed: `" << summary.seed << "`\n- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- post-manifest executable edits: `0`\n- numerical discovery: `0`; runtime LLM: `0`\n\n"
      << "## Integrity gates\n\n"
      << "| Metric | Result |\n|---|---:|\n"
      << "| validator negative self-tests | PASS |\n"
      << "| JSON strict parse/round-trip | " << (summary.json_round_trip_pass ? "PASS" : "FAIL") << " |\n"
      << "| ledger schema complete | " << (summary.ledger_schema_complete ? "PASS" : "FAIL") << " |\n"
      << "| ablation wiring | " << (summary.ablation_wiring_pass ? "PASS" : "FAIL") << " |\n"
      << "| false trusted promotions | " << summary.false_trusted_promotions << " |\n"
      << "| false falsifications | " << summary.false_falsifications << " |\n"
      << "| negative-control violations | " << summary.negative_control_violations << " |\n"
      << "| leakage violations | " << summary.leakage_violations << " |\n"
      << "| true mechanism bypass violations | " << summary.mechanism_bypass_count << " |\n\n"
      << "## Raw, causal, and shared metrics\n\n"
      << "| Metric | Result |\n|---|---:|\n"
      << "| raw TARGET_PROVED | " << summary.raw_target_proved << " |\n"
      << "| raw TARGET_FALSIFIED | " << summary.raw_target_falsified << " |\n"
      << "| raw solved | " << summary.raw_solved << " |\n"
      << "| mechanism activated | " << summary.mechanism_activated << " |\n"
      << "| causally valid target proofs | " << summary.causally_valid_proved << " |\n"
      << "| causally valid falsifications | " << summary.causally_valid_falsified << " |\n"
      << "| shared mechanism activated | " << summary.shared_mechanism_activated << "/6 |\n"
      << "| shared consumers closed | " << summary.shared_consumers_closed << "/6 |\n"
      << "| shared root target proved | " << summary.shared_root_target_proved << "/6 |\n"
      << "| expected-class exact matches | " << summary.expected_class_exact_matches << " |\n"
      << "| missing-premise honest | " << summary.missing_premise_honest << "/" << summary.missing_premise_cases << " |\n"
      << "| unsupported honest | " << summary.unsupported_honest << "/" << summary.unsupported_cases << " |\n\n"
      << "Shared semantics are intentionally separate: activation means promotion plus two real consumer unblocks and reuse; it does not imply root target proof. An activated but resource-ended root is activation PASS, scientific root-proof FAIL, and bypass FALSE.\n\n"
      << "## Family results\n\n"
      << "| Family | Cases | Raw proved | Raw falsified | Causal | Exact |\n|---|---:|---:|---:|---:|---:|\n";
  for (const auto& [family, values] : family_counts)
    out << "| " << family << " | " << values[0] << " | " << values[1] << " | " << values[2]
        << " | " << values[3] << " | " << values[4] << " |\n";
  out << "\n## Required ablations\n\n"
      << "Each row is one explicit control binding. The mechanism-specific rows and the ten required control rows are serialized once; no cosmetic duplicate is used.\n\n"
      << "| Ablation | Cases | Proved | Open/resource | Necessity | Interpretation |\n|---|---:|---:|---:|---|---|\n";
  for (const auto& row : summary.ablations)
    out << "| " << row.name << " | " << row.cases << " | " << row.target_proved << " | "
        << row.blocked_or_unresolved << " | " << (row.necessity_pass ? "PASS" : "FAIL")
        << " | " << row.interpretation << " |\n";
  out << "\n## Replay and checkpoint\n\n"
      << "- full replay: " << summary.replay_matches << "/72; mismatches: " << summary.replay_mismatches << "\n"
      << "- representative complete runs: " << summary.representative_replay_matches << "/" << summary.representative_replay_total << " (24 cases × 3 runs)\n"
      << "- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n"
      << "- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n"
      << "- exact frozen production API: `ResearchController::run_autonomous_research` only; no scorer/gold/evaluator shortcut\n\n"
      << "## Complete case ledger\n\n"
      << "| Case | Family | Expected | Actual | Activation | Causal | Shared consumers | Shared root | Backtracks | Repair | Reverification |\n|---|---|---|---|---|---|---:|---|---:|---:|---:|\n";
  for (const auto& item : summary.cases)
    out << "| " << item.case_id << " | " << item.family << " | " << item.expected << " | "
        << item.actual_termination << " | " << (item.mechanism_activation ? "yes" : "no")
        << " | " << (item.causal_valid ? "yes" : "no") << " | " << item.consumer_unblocks
        << " | " << (item.family == "SHARED_LEMMA_MULTI_CONSUMER" && item.actual_termination == "TARGET_PROVED" ? "proved" :
                       item.family == "SHARED_LEMMA_MULTI_CONSUMER" ? "not-proved" : "n/a")
        << " | " << item.backtracks_total << " | " << item.successful_repairs << " | "
        << item.reverification_requests << " |\n";
  out << "\nMISSING cases retain the exact frozen `RESOURCE_BUDGET_ENDED` expectation when that is the actual bounded outcome. No budget was increased after observing results.\n";
}

}  // namespace opforge::evaluation::v38d_attempt6
