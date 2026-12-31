# ADR 028 · Incremental Max mesh conversion

Accepted for development v24. Extends [ADR 027](027-viewport-profiling.md).

## Context

A scene with ten independent layouts can hide candidate limits and allocation costs that affect one large modifier. Moving a local helper also made the adapter convert every vertex and validate every triangle again, even when generation reused most panels.

## Decision

Use a shared 131,072 candidate ceiling. Preserve the independent payload, cell, field and sweep limits. Preflight the ordered CPU merge including cached pieces and reserve the required arrays once. Group up to 131,072 placements in detailed display, subject to the triangle, batch and detail budgets.

Keep at most one reusable set of input points, converted points and base faces per modifier. An evaluation checks it out exclusively. A concurrent evaluation can build from scratch. A change in vertex count, face count, units, plane or elevation forces reconversion. Reuse requires equal source positions at the same indices. A face also needs the same ordered indices, visibility bits and smoothing group, and all three positions must match. Revalidate changed faces after float conversion. Apply material IDs, map channels and explicit normals from the current result every time.

Publish a fresh complete Max mesh. Keep pointers into Max-owned output out of the cache. Skip retention for small meshes, low available memory, disabled panel caching, draft, sampled, proxy, baking and render evaluations. Discard an incomplete checkout on failure. Poll cancellation at merge and conversion boundaries.

## Consequences

A localized edit can save conversion and validation work. Comparing indices and writing the destination still take linear time. Insertions that shift indices may invalidate much of the cache. The [performance guide](../performance.md#one-modifier-with-100000-panels) documents memory costs, diagnostics and the reproducible edit check.
