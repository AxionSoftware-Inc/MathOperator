#include "opforge/constraints/layer22.hpp"

#include "opforge/atlas/seed.hpp"

#include <algorithm>
#include <chrono>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

namespace opforge::constraints {

#include "layer22/private_helpers.inc"
#include "layer22/model.inc"
#include "layer22/search_helpers.inc"
#include "layer22/search_engine.inc"
#include "layer22/benchmark_fixtures.inc"
#include "layer22/benchmark_model.inc"
#include "layer22/benchmark_suite.inc"
#include "layer22/benchmark_report.inc"

}  // namespace opforge::constraints
