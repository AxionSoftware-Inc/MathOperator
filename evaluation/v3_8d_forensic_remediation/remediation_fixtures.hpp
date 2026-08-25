#pragma once

#include "../v3_8d_release_evaluation/future_attempt_template.hpp"

#include <vector>

namespace opforge::evaluation::v38d_forensic_remediation {

namespace release = v38d_release;

enum class DevelopmentFamily { MultiStep, AuxiliaryLemma, VerifiedReuse, Backtrack };

release::FutureAttemptCase make_case(DevelopmentFamily family);
std::vector<release::FutureAttemptCase> build_corrected_cases();
release::EvaluationProvenance development_provenance();

}  // namespace opforge::evaluation::v38d_forensic_remediation
