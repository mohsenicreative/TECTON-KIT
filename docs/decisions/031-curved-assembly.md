# ADR 031 · Incremental assembly for finished and curved panels

Accepted for development v27. Extends [ADR 030](030-partial-reuse.md).

## Context

An edit to a single influence could repeat triangle index adjustment across a textured layout. The path generator also rebuilt every bend, split, UV interpolation and shading result even when the input panels were unchanged.

## Decision

Reuse a page of 256 consecutive pieces only at the original vertex offset and with identical immutable pieces. Copy face-aligned smoothing groups, explicit normals and rim charts with the geometry. Reattach each surface range using the destination face cursor. Keep UV indices local to their range. Use ordinary assembly for channels that are present but lack one entry per face.

Compare route stations, normals, joints, shift, seam and mapping settings by value. Local field updates on matching unwrapped paths can reuse developed coordinates. Keep full sampling for changes to periodic guides and world-space fields.

Retain finished path panels in the remaining panel allowance after flat geometry and pages. Each entry holds a weak reference to the original immutable flat piece. Require the same piece at the same slot, equal routes, bend modes and edge settings before using a finished panel. Validate depth bounds on every evaluation. Charge the original geometry and work costs on every hit. Merge panel-local indices into a fresh result and update probe ranges. Discard cached results on route or shading changes. Sampled previews skip retention of swept output.

## Consequences

Memory accounting includes the route, slot array, cached mesh and surface buffers. A limited allowance may leave no room for finished panels. Working memory during evaluation includes the previous cache, new results and host copies. A cold sweep incurs extra allocations. Full mesh publication and UV range copies still scale with layout size.

See [path controls](../paths.md#reusing-curved-panels) and [performance diagnostics](../performance.md#reading-preview-diagnostics).
