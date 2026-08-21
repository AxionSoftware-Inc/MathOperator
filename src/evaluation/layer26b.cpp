#include "opforge/evaluation/layer26b.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/constraints/layer22.hpp"
#include "opforge/formal/layer25.hpp"
#include "opforge/generation/layer21.hpp"
#include "opforge/proof/planning.hpp"
#include "opforge/semantic/core.hpp"
#include "opforge/verification/layer19.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace opforge::evaluation26b {
namespace {

using namespace semantic;
using reasoning::Problem;

#include "layer26b/private_model_helpers.inc"
#include "layer26b/suite_fixtures.inc"
#include "layer26b/scoring.inc"
#include "layer26b/report_serialization.inc"

}  // namespace

#include "layer26b/orchestrator.inc"

}  // namespace opforge::evaluation26b
