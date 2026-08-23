#pragma once

#include "opforge/research/v3.hpp"

#include <string>
#include <vector>

namespace opforge::evaluation::v38 {

struct CaseDescriptor {
  std::string case_id;
  std::string family;
  std::string expected_class;
  std::size_t ordinal{0};
  bool ablation_subset{false};
};

struct GeneratedCase {
  CaseDescriptor descriptor;
  research::v3::ResearchProblem problem;
};

// The descriptor is evaluator-only metadata. build_problem deliberately
// copies none of its evaluator fields into ResearchProblem.
std::vector<CaseDescriptor> descriptors();
research::v3::ResearchProblem build_problem(const CaseDescriptor& descriptor);
std::vector<GeneratedCase> generated_cases();

std::string manifest_json();
std::string manifest_digest();

}  // namespace opforge::evaluation::v38
