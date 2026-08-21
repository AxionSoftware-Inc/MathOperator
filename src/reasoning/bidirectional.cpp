#include "opforge/reasoning/bidirectional.hpp"

#include "opforge/atlas/loader.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <utility>

namespace opforge::reasoning {

namespace {
using namespace semantic;
#include "bidirectional/private_matching_and_engine.inc"
#include "bidirectional/benchmark_fixtures.inc"
}  // namespace

#include "bidirectional/model_and_engine.inc"
#include "bidirectional/benchmark_report.inc"

}  // namespace opforge::reasoning
