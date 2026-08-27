# V4-A A10.5 scheduler suppression and coalescing

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A10.5 connects the dependency-aware research cache to the evidence-sensitive
scheduler through `ResearchSchedulerCoordinator`. The coordinator owns one
canonical work group per dependency-aware research state and separates three
cases that must not be conflated:

- `Execute`: a new group may spend search budget;
- `Coalesced`: an identical request is already in flight;
- `Suppressed`: the same state already completed or was cached.

Invalid states are `Rejected` before they reach either scheduler or cache.

## Integration contract

`WorkIdentity` now carries an optional dependency digest. Existing V4-A work
without explicit dependencies preserves its previous canonical form; research
work with dependencies gets a distinct scheduler group for each canonical
dependency set.

On admission, the coordinator validates the state, creates the
`DependencyAwareCacheKey`, checks cached results, checks the ordinary
evidence-sensitive scheduler, and finally registers an in-flight group. A
duplicate request arriving before completion is `Coalesced`, even though it
has not yet been recorded as unresolved. Completion moves the group to either
the unresolved or accepted cache state. Subsequent identical requests are
`Suppressed`.

Dependency invalidation clears the corresponding scheduler identity and
removes the affected cache entry. Other dependency groups remain suppressed.
The coordinator therefore avoids both duplicate in-flight execution and a
global try-once policy.

## Trust boundary

The coordinator only controls execution admission; it does not promote a
search result to proof. Proof/model certificates still require their existing
independent replay and exact-evidence checks. Changed strategy, context,
regime, evidence, or dependency identity produces a distinct work key. No
external challenge IDs, expected classifications, evaluator data, or
target-specific production rules are used.

## Tests and result

`v4a/tests/a10_scheduler_coordinator_tests.cpp` covers:

- identical in-flight requests coalescing and later unresolved suppression;
- independent dependency-specific scheduler groups;
- accepted-result suppression;
- selective invalidation reopening only the affected dependency group;
- canonical dependency ordering and dependency digest projection;
- invalid bounded-state rejection at the coordinator boundary.

The isolated Release test and full V4-A Release suite passed **38/38**.
The isolated AddressSanitizer/UndefinedBehaviorSanitizer test passed **1/1**.

## Deliberate scope boundary

This integration is an in-memory coordinator. Persistence, distributed worker
ownership, cancellation policy, and complete budget/unknown outcome accounting
remain outside A10.5 and are addressed by later A10 tasks.
