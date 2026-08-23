#include "problem_generator.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

using namespace opforge;
using namespace opforge::evaluation::v38b;

void check(bool condition, const std::string& message) {
  if (!condition) {
    std::cerr << "HARNESS_SMOKE_FAIL: " << message << '\n';
    std::abort();
  }
}

}  // namespace

int main() {
  std::string reason;
  check(preflight_validate(&reason), "fresh generated inputs validate before manifest materialization: " + reason);
  const auto cases = generated_cases();
  check(cases.size() == 72, "smoke sees exactly the intended scientific cardinality");
  const auto& sample = cases.front().problem;
  const auto payload = research::v3::ResearchProblemCodec::serialize(sample);
  const auto decoded = research::v3::ResearchProblemCodec::deserialize(payload);
  check(decoded.success && decoded.problem.has_value(), "problem serialization round-trips");
  check(research::v3::ResearchProblemCodec::semantically_equivalent(sample, *decoded.problem),
        "problem semantics, context/regime, assumptions and relation contracts round-trip");
  check(!sample.relation_contracts.empty(), "explicit relation contract is present in solver input");
  check(std::any_of(sample.relation_contracts.begin(), sample.relation_contracts.end(),
                    [](const auto& contract) { return contract.relation_name == "b8_defined_alias"; }),
        "alias/canonical relation contract survives generation");
  check(sample.metadata.problem_id.find("v38_fresh_case") == std::string::npos,
        "historical case IDs are absent from solver input");
  check(sample.metadata.problem_id.find("u38_") == std::string::npos,
        "historical problem content is absent from solver input");
  check(manifest_json().find("gold") == std::string::npos &&
            manifest_json().find("scorer") == std::string::npos,
        "manifest serialization has no scorer/gold payload");
  std::cout << "HARNESS_SMOKE_ONLY=PASS cases_excluded_from_scoring=72\n";
  return 0;
}
