# ADR 033 · Cache history, GPU buffers and shutdown tracing

Accepted for development v29. Extends [ADR 032](032-retention-and-shutdown.md).

## Context

A fixed regional cache repeatedly retained panels that changed on the next edit. Equal-sized detailed material groups uploaded identical sequential indices. An intermittent nonzero Max Batch exit after a successful script left no evidence of whether Pattern reached its shutdown callback.

## Decision

When a complete evaluation cannot retain all pieces, prefer exact hits at the same slots. Next visit previously empty slots, rotating the starting offset within each of up to 64 ranges. Use any remaining space for changed pieces. Reuse requires the same immutable job checks as before. The cursor is local to the cache and does not change assembly order. A sampled preview retains the existing preview policy.

Within one Nitrous detail build, share a sequential index buffer by corner count. All groups use 32-bit indices and emit one distinct corner per vertex. Never share positions, normals or UVs based on size alone. Reserve known corner counts, release each consumed prior group and discard the cached stream vector when detail is disabled or its estimate shrinks. Keep the existing conservative detail preflight.

The Batch parent creates per-process Windows events with an unpredictable run identifier. Pattern signals initialization, shutdown entry and drain completion, then unload entry and cleanup completion. No scene property, file path or scripting callback participates in signaling. Dispose the events after reading them and restore the parent's environment. Keep both listener and exit-code checks.

## Consequences

The reuse policy can take several edits to adapt. Hit count depends on budget and workload. A global edit can invalidate all history. Peak working memory still includes results in flight. GPU driver allocations are outside the reported stream payload. The index-sharing invariant must be revisited if a future renderer uses remapped indices.

See [the measurements](../performance.md#v29-cache-and-viewport) and [the shutdown controls](../max2027.md#trace-module-shutdown). A missing signal does not identify a faulting component.
