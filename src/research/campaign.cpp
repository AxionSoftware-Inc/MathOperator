#include "opforge/research/campaign.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/patterns/analyzer.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace opforge::research {

#include "campaign/model_and_checkpoint.inc"
#include "campaign/private_orchestration_helpers.inc"
#include "campaign/orchestrator.inc"
#include "campaign/report.inc"

}  // namespace opforge::research
