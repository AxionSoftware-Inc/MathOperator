#include "opforge/formal/layer25.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/proof/planning.hpp"
#include "opforge/search/layer24.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <spawn.h>
#include <string_view>
#include <sys/select.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace opforge::formal25 {

#include "layer25/private_backend_helpers.inc"
#include "layer25/model.inc"
#include "layer25/lean_backend.inc"
#include "layer25/benchmark_fixtures.inc"
#include "layer25/benchmark_report.inc"

}  // namespace opforge::formal25
