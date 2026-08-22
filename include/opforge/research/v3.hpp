#pragma once

// Stable V3.0 architecture facade. Execution/controller code is intentionally
// absent; later V3 layers may depend on these contracts without changing the
// V2 API surface.
#include "opforge/research/v3/conjecture.hpp"
#include "opforge/research/v3/feedback.hpp"
#include "opforge/research/v3/failure.hpp"
#include "opforge/research/v3/problem.hpp"
#include "opforge/research/v3/state.hpp"
#include "opforge/research/v3/strategy.hpp"
#include "opforge/research/v3/trace.hpp"
