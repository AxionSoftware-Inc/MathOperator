#include "opforge/verification/layer19.hpp"

#include "opforge/atlas/seed.hpp"
#include "opforge/research/campaign.hpp"
#include "opforge/search/quotient.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <set>
#include <sstream>
#include <utility>

namespace opforge::verification {

namespace {
#include "layer19/private_verifier.inc"
#include "layer19/benchmark_fixtures.inc"
}  // namespace

#include "layer19/model_and_orchestrator.inc"
#include "layer19/benchmark_report.inc"

}  // namespace opforge::verification
