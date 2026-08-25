#include "future_attempt_template.hpp"

namespace opforge::evaluation::v38d_release {

FutureAttemptReport run_future_attempt_template(
    const std::vector<FutureAttemptCase>& frozen_cases) {
  FutureAttemptReport report;
  std::vector<ReleaseScientificCaseRecord> records;
  report.cases.reserve(frozen_cases.size());
  records.reserve(frozen_cases.size());
  for (const auto& item : frozen_cases) {
    report.cases.push_back(evaluate_release_case(item.problem, item.policy,
                                                 item.contract, item.provenance));
    records.push_back(report.cases.back().record());
  }
  report.aggregate = ReleaseScorer::score(records);
  return report;
}

}  // namespace opforge::evaluation::v38d_release
