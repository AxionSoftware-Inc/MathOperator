#include "opforge/evaluation/layer26.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/atlas/seed.hpp"
#include "opforge/semantic/core.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace opforge::evaluation26 {
namespace {

#include "layer26/private_scoring_helpers.inc"
#include "layer26/model.inc"
#include "layer26/grand_evaluation.inc"
#include "layer26/report.inc"

}  // namespace opforge::evaluation26
