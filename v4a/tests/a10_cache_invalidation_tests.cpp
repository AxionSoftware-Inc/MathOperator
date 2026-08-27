#include "opforge/v4a/research.hpp"

#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;
using namespace opforge::v4a::research;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A10.4 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState state_fixture() {
  const auto h = Type::space("H-A10.4-cache");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.4-cache", op);
  BoundedSearchState state;
  state.target = {a, a, "cache-target"};
  state.context.regime_id = "regime-A10.4-cache";
  state.context.refresh_id();
  state.regime_id = state.context.regime_id;
  state.evidence_state_digest = "base-evidence-A10.4";
  state.strategy = strategy_contract(StrategyKind::BidirectionalProof);
  state.budget = {16, 0, 16, 0};
  return state;
}

void test_dependency_key_is_canonical_and_valid() {
  const auto state = state_fixture();
  const auto ordered = dependency_cache_key(
      state, {{"lemma-B-A10.4", "v0"}, {"lemma-A-A10.4", "v0"}});
  const auto reversed = dependency_cache_key(
      state, {{"lemma-A-A10.4", "v0"}, {"lemma-B-A10.4", "v0"}});
  require(ordered.valid() && reversed.valid(), "valid dependency cache key was rejected");
  require(ordered.canonical() == reversed.canonical(),
          "dependency ordering changed the cache key");
  require(ordered.canonical().find("lemma-A-A10.4") <
              ordered.canonical().find("lemma-B-A10.4"),
          "dependency canonical order is not deterministic");
}

void test_only_affected_dependency_reopens() {
  const auto state = state_fixture();
  const auto key_a = dependency_cache_key(state, {{"lemma-A-A10.4", "v0"}});
  const auto key_b = dependency_cache_key(state, {{"lemma-B-A10.4", "v0"}});
  DependencyAwareResearchCache cache;
  cache.record_unresolved(key_a);
  cache.record_accepted(key_b);
  require(cache.entry_count() == 2, "cache did not retain independent obligations");
  require(!cache.admit(key_a).execute() && !cache.admit(key_b).execute(),
          "recorded obligations were not suppressed");

  require(cache.invalidate_dependency("lemma-A-A10.4", "v1") == 1,
          "changed dependency did not invalidate exactly one entry");
  require(cache.admit(key_a).admission == CacheAdmission::Execute,
          "affected obligation did not reopen");
  require(cache.admit(key_b).admission == CacheAdmission::Suppressed,
          "unrelated obligation reopened after dependency change");

  const auto fresh_a = dependency_cache_key(state, {{"lemma-A-A10.4", "v1"}});
  cache.record_unresolved(fresh_a);
  require(cache.admit(fresh_a).admission == CacheAdmission::Suppressed,
          "fresh dependency state was not recordable");
  require(cache.invalidate_dependency("lemma-A-A10.4", "v1") == 0,
          "unchanged dependency digest invalidated an entry");
}

void test_invalid_keys_fail_closed() {
  DependencyAwareResearchCache cache;
  const DependencyAwareCacheKey invalid;
  const auto decision = cache.admit(invalid);
  require(decision.admission == CacheAdmission::Rejected && !decision.execute(),
          "invalid dependency cache key was admitted");
  cache.record_unresolved(invalid);
  require(cache.entry_count() == 0, "invalid cache key was recorded");

  const auto state = state_fixture();
  auto invalid_state = state;
  invalid_state.target.right = Term::scalar("1");
  require(!dependency_cache_key(invalid_state).valid(),
          "invalid bounded state produced a valid dependency cache key");
  require(cache.invalidate_dependency("missing", "v1") == 0,
          "missing dependency invalidation changed cache state");
}

}  // namespace

int main() {
  test_dependency_key_is_canonical_and_valid();
  test_only_affected_dependency_reopens();
  test_invalid_keys_fail_closed();
}
