# ADR 024 · Per-view Nitrous display and background refinement

Accepted for development v20. Extends [ADR 023](023-scheduling.md).

## Context

Changing the evaluated mesh in response to camera movement can affect downstream modifiers and makes two different views of one object disagree about geometry. A progressive timer alone still performs expensive generation on the Max thread.

## Decision

Keep the two optimizations independent. Nitrous mode returns a transient TriObject with full geometry. Its shallow copies preserve the display implementation and normal channel validity. Point or geometry invalidation retires the bounds. PrepareDisplay prepares the native mesh and realizes indexed lines through the Max graphics driver. Per-view items select native detail or those lines using projected extent. Failure to prepare the wire item leaves ordinary mesh display available. The adapter owns all graphics handles. No GPU resources or camera choices are serialized.

Progressive mode submits owned input and settings to one coordinator with at most two waiting requests. CPU generation uses the shared pool. The worker never polls Max, reads a node or calls Qt. A host timer checks completion and requests evaluation. Only a matching revision, owner, time and boundary may consume the result once. Invalidation cancels obsolete requests. An unavailable or rejected result falls back to foreground evaluation. Shutdown drains the coordinator before the pool.

## Consequences

Camera movement can reuse hardware buffers. The first build still computes the full mesh and retains additional preview data. Progressive refinement can overlap editing but publication and conversion remain foreground work. Referenced inputs and inspection have stricter eligibility limits documented in the [performance guide](../performance.md). Verify geometry and rendering in Batch and use a separate full-host camera test for the display path.
