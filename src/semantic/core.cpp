#include "opforge/semantic/core.hpp"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <utility>

namespace opforge::semantic {

namespace {
#include "core/private_type_and_migration.inc"
}  // namespace

#include "core/model_and_ids.inc"
#include "core/declarations.inc"
#include "core/type_system.inc"
#include "core/atlas_adapter.inc"

}  // namespace opforge::semantic
