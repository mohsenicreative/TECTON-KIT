# ADR 029 · Spatial reuse and background projection

Accepted for development v25. Extends [ADR 028](028-incremental-conversion.md) and [ADR 024](024-viewport.md).

## Context

A small helper move previously enumerated the full lattice and sampled every influence, even when only a few cached pieces changed. Mesh projection also kept the second progressive pass on the Max thread.

## Decision

Allow spatial reuse when the previous ordered cache contains every job and its generating inputs still match. Require the same normalized boundary, cut mask, dimensions, distribution, motif, repeat, finishing settings and frame. For a changed pivot or nonperiodic spline, project both old and new segment bounds into the layer sampling coordinates. Expand each by its own falloff radius. Outside both bounds the raw weight stays zero, including when subsequent operations invert it. Any other layer setting change disables this shortcut.

Scan the cached anchors in order. Reuse the complete immutable piece outside the affected regions. Inside, evaluate the entire ordered layer stack and compare the resulting job before rebuilding. Apply the existing aggregate work, payload and validation checks. Skip this shortcut for samples, paths, partial caches, bitmap data and heatmap inspection. Preserve the full generation path as the reference.

For eligible progressive mesh projection, copy the target vertices, triangles, selection and projection settings into the CPU ticket. The worker builds a private projection index. The host compares the current target and settings alongside the existing stamp, boundary, layers and openings before consuming geometry and coverage together. Failed or stale results can fall back to synchronous evaluation. Keep scene access, timers and SDK mesh conversion on the host.

Limit the sum of conversion array reservations across live modifiers to 256 MiB. Release reservations on destruction, including allocation failure. Cap the per-evaluation panel retention allowance at one thirty-second of available physical memory. Release disabled distance entries and stale projection data when switching modes.

## Consequences

Local edits avoid most field evaluations on complete layouts. Anchor scanning, ordered mesh assembly, conversion and output storage still scale with total geometry. Large or fragmented spline bounds can conservatively include many unchanged panels. The conversion allowance excludes Max-owned meshes, transient allocations, GPU storage, projection indices and panel caches. See [performance controls](../performance.md).
