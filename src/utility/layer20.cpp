#include "opforge/utility/layer20.hpp"

#include "opforge/research/campaign.hpp"
#include "opforge/reasoning/bidirectional.hpp"
#include "opforge/search/quotient.hpp"

#include <algorithm>
#include <chrono>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

namespace opforge::utility {

namespace {
using namespace semantic;
using reasoning::GoalSearchResult;
using reasoning::GoalSearchStatus;
using reasoning::Problem;
using reasoning::GoalRule;
#include "layer20/private_search_helpers.inc"
#include "layer20/benchmark_model_and_fixtures.inc"
#include "layer20/benchmark_suite.inc"
}  // namespace

#include "layer20/public_model_and_api.inc"
#include "layer20/benchmark_report.inc"

}  // namespace opforge::utility
