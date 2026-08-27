# V4-A A10.4 dependency-aware cache keys and invalidation

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A10.4 adds a cache boundary that understands which evidence dependencies an
obligation actually used. It complements the existing evidence-sensitive
scheduler; it does not replace scheduler admission or globally mark every
research request as tried.

## Key contract

`DependencyAwareCacheKey` contains the canonical scheduler work identity plus
an ordered set of `(dependency ID, evidence digest)` pairs. The dependency
list is serialized canonically, so equivalent orderings identify the same
obligation. `dependency_cache_key()` refuses to construct a valid key from an
invalid bounded research state.

Both unresolved and accepted entries are retained. Re-admitting an identical
key returns `Suppressed`. A changed dependency digest is represented by an
evidence change event. `invalidate_dependency(id, new_digest)` removes only
entries that mention `id` with a different digest. Entries depending on other
IDs remain suppressed, including previously accepted entries.

This gives the engine a precise local invalidation primitive: a new lemma,
premise, model bound, or verifier fact can reopen obligations that depend on
it without discarding unrelated cached work. The broader scheduler identity
still carries the full evidence-state digest and remains the integration point
for A10.5.

## Trust and fail-closed behavior

Empty work-identity fields, malformed dependency pairs, duplicate dependency
IDs, and invalid research states are rejected and never recorded. An
unchanged dependency digest does not invalidate an entry. The cache stores
identities and admission state only; mathematical truth still requires the
proof/model certificate boundaries already defined in V4-A.

No external challenge IDs, expected classifications, evaluator data, or
target-specific rules enter the production implementation.

## Tests and result

`v4a/tests/a10_cache_invalidation_tests.cpp` covers deterministic dependency
ordering, suppression of unresolved and accepted entries, selective reopening
of exactly the affected dependency, unchanged-digest stability, invalid-key
rejection, and invalid-state rejection.

The isolated Release test and full V4-A Release suite passed **37/37**.
The isolated AddressSanitizer/UndefinedBehaviorSanitizer test passed **1/1**.

## Deliberate scope boundary

This task provides dependency-aware identity and local invalidation. It does
not yet coalesce scheduler execution, persist a dependency graph across runs,
or automatically derive dependency manifests from every proof trace. Those
concerns remain in A10.5 and later.
