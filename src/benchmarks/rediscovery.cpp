#include "opforge/benchmarks/rediscovery.hpp"
#include "opforge/atlas/seed.hpp"
#include "opforge/research/campaign.hpp"
#include "opforge/synthesis/candidate.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>

namespace opforge::benchmarks {

using atlas::Atlas;
using atlas::RelationKind;
using numerics::Grid;
using numerics::NumericObject;

#include "rediscovery/historical_engine.inc"
#include "rediscovery/blind_harness.inc"
#include "rediscovery/scaling_and_fixtures.inc"

}  // namespace opforge::benchmarks
