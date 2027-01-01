# ADR 032 · Memory pressure and shutdown in Max

Accepted for development v28. Extends [ADR 023](023-scheduling.md) and [ADR 031](031-curved-assembly.md).

## Context

A partial cache could fill up with panels from the start of the layout. Temporary panel arrays also survived until the whole output and its cache had been built. Some Max Batch processes failed after the listener reported a successful test.

## Decision

For a complete evaluation whose pieces exceed the available cache, divide the ordered slots into up to 64 consecutive ranges. Visit one slot per range each round. Charge the actual stored size of each accepted piece and skip entries that do not fit. Retain the existing exact job checks and assemble in the original order. Keep sampled previews on their separate retention path. The range order approximates spatial coverage only when the generator emits nearby panels together.

Release the pending index list once the helpers finish. Drop the job vector before allocating the output mesh on full evaluations. A sampled preview still needs its unshown jobs for cache matching. Release each result reference after copying its geometry, attributes and probe offsets. Build assembly pages from retained pieces. Check cancellation while matching cached jobs, selecting retained pieces, scanning the path depth range and splitting faces across stations. Worker threads check the stop token between panel builds. Host polling stays on the coordinator.

On Max's system shutdown notification, cancel and drain progressive refinements before joining the worker pool. Unregister the callback at module unload and repeat the drain there. Concurrent worker shutdown callers wait for a single join operation. Keep thread joins out of DllMain. Standalone callers can still shut the pool down explicitly.

In Nitrous, wait until after culling and draw consolidation to request individual wire handles. Keep aggregate and detailed draw paths independent. Skip detailed grouping when even the minimum data for the nonempty probes exceeds the detail budget.

## Consequences

The cache allowance limits retained storage. Temporary output, the previous cache, shared pages and host copies can coexist. Sparse caches may contain fewer complete assembly pages. A stop request cannot interrupt an allocation or an SDK call already in progress.

The [Batch control](../max2027.md#isolate-the-batch-profile) checks the native scene lifecycle separately. A success marker with a nonzero process exit remains a failed test. Earlier worker teardown reduces the time workers coexist with host shutdown. It does not establish the cause of the earlier exceptions.
