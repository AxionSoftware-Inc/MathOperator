#include "opforge/search/layer24.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/atlas/seed.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

namespace opforge::search24 {

#include "layer24/private_helpers.inc"
#include "layer24/model_and_index.inc"
#include "layer24/engine.inc"
#include "layer24/result_model.inc"
#include "layer24/benchmark_fixtures.inc"
#include "layer24/benchmark_report.inc"

}  // namespace opforge::search24
