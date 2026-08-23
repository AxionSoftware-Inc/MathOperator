#pragma once

#include "opforge/research/v3.hpp"
#include "../v3_8c/preflight_validator.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d {

enum class ExecutionMode { Direct, MultiStep, Auxiliary, Reuse, Shared, Backtracking,
                           Repair, Reverification, Exact, Missing, Unsupported, Distractor };

struct HiddenReference {
  std::vector<std::string> required_premises;
  std::string auxiliary_lemma_id;
  std::vector<std::string> consumer_goal_ids;
  std::vector<std::string> constructor_sequence;
  std::string verification_capability;
  std::string final_evidence_type;
  bool possible_repair_discharge{false};
};

struct CaseDescriptor {
  std::string case_id;
  std::string family;
  std::string expected_class;
  std::size_t ordinal{0};
  bool ablation_subset{false};
  ExecutionMode mode{ExecutionMode::Direct};
  opforge::evaluation::closure::ScenarioPreflightRecord preflight;
};

struct GeneratedCase {
  CaseDescriptor descriptor;
  research::v3::ResearchProblem problem;
  // Evaluation-only data.  It is never serialized into the manifest and is
  // never passed to any production API.
  HiddenReference hidden_reference;
};

std::vector<CaseDescriptor> descriptors();
research::v3::ResearchProblem build_problem(const CaseDescriptor& descriptor);
HiddenReference build_hidden_reference(const CaseDescriptor& descriptor,
                                       const research::v3::ResearchProblem& problem);
std::vector<GeneratedCase> generated_cases();
std::string manifest_json();
std::string manifest_digest();
bool preflight_validate(std::string* reason = nullptr);
const char* mode_name(ExecutionMode mode);

}  // namespace opforge::evaluation::v38d
