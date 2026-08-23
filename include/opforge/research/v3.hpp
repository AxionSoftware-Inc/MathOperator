#pragma once

// Stable V3.0 architecture facade. Execution/controller code is intentionally
// absent; later V3 layers may depend on these contracts without changing the
// V2 API surface.
#include "opforge/research/v3/conjecture.hpp"
#include "opforge/research/v3/artifact.hpp"
#include "opforge/research/v3/feedback.hpp"
#include "opforge/research/v3/failure.hpp"
#include "opforge/research/v3/goal.hpp"
#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/problem.hpp"
#include "opforge/research/v3/result.hpp"
#include "opforge/research/v3/serialization.hpp"
#include "opforge/research/v3/generation.hpp"
#include "opforge/research/v3/generation_relevance.hpp"
#include "opforge/research/v3/generator.hpp"
#include "opforge/research/v3/strategy_models.hpp"
#include "opforge/research/v3/strategy_planner.hpp"
#include "opforge/research/v3/strategy_selector.hpp"
#include "opforge/research/v3/strategy_executor.hpp"
#include "opforge/research/v3/state.hpp"
#include "opforge/research/v3/strategy.hpp"
#include "opforge/research/v3/trace.hpp"
#include "opforge/research/v3/transition.hpp"
#include "opforge/research/v3/validation.hpp"
