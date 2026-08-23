#pragma once

#include "opforge/research/v3.hpp"

#include <string>
#include <vector>

namespace opforge::evaluation::v38b {

enum class ExecutionMode {
  DirectProof,
  MultiStep,
  AuxiliaryLemma,
  LemmaReuse,
  SharedLemma,
  Backtracking,
  Repair,
  Reverification,
  ExactCounterexample,
  MissingPremise,
  Unsupported,
  Distractor
};

struct CaseDescriptor {
  std::string case_id;
  std::string family;
  std::string expected_class;
  std::size_t ordinal{0};
  bool ablation_subset{false};
  ExecutionMode mode{ExecutionMode::DirectProof};
};

struct GeneratedCase {
  CaseDescriptor descriptor;
  research::v3::ResearchProblem problem;
};

std::vector<CaseDescriptor> descriptors();
research::v3::ResearchProblem build_problem(const CaseDescriptor& descriptor);
std::vector<GeneratedCase> generated_cases();
std::string manifest_json();
std::string manifest_digest();
bool preflight_validate(std::string* reason = nullptr);

const char* mode_name(ExecutionMode mode);

}  // namespace opforge::evaluation::v38b
