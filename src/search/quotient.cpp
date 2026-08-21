#include "opforge/search/quotient.hpp"

#include "opforge/atlas/loader.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>

namespace opforge::search {

namespace {
#include "quotient/private_helpers.inc"
}  // namespace

#include "quotient/model.inc"
#include "quotient/engine.inc"
#include "quotient/benchmark_fixtures.inc"
#include "quotient/benchmark_report.inc"

}  // namespace opforge::search
