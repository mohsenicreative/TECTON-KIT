# ADR 035 · Interactive shading and automatic redraws

Accepted for development v31.

## Context

Angle-weighted normals used to recompute the corner angle for every compatible neighbor. An expensive panel could delay cancellation until the next job. Multiple progressive modifiers could each request a full redraw in the same event cycle.

## Decision

Process incident faces in their existing order per vertex. Compute each corner contribution once and store it in scratch space bounded by the existing 128-face valence limit. Keep the crease comparison, smoothing bits, bias and normal fallback. Preserve the quadratic work charge for compatibility checks.

Pass an optional cancellation callback to panel construction and shading. Coordinators may poll the host. Helpers check the stop token and shared job error only. Check every 1,024 copied vertices or triangles and every 256 entries during adjacency, smoothing and normal accumulation. Discard unfinished output through the existing typed error path.

Keep revision and handle checks on each automatic refinement. Notify dependents individually, then share one pending 8 ms Qt timer for the explicit redraw. It retains no scene pointers. Ignore queued work during shutdown and preserve immediate manual refinement. Two transient read-only counters measure requests and redraw calls across modifiers without changing saved scenes.

## Consequences

The timer interval is a target. A busy host can deliver it later. Max may redraw separately, so counters measure only this plug-in’s automatic requests. Polling is cooperative and does not interrupt allocation, SDK calls or every geometric operation. The [measurements](../performance.md#v31-shading-and-redraws) separate CPU shading from host display.
