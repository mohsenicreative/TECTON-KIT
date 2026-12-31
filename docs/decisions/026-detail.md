# ADR 026 · Attribute-aware Nitrous detail instances

Accepted for development v22. Extends [ADR 025](025-instancing.md).

## Context

Wire boxes help at a distance but hide surface appearance. Two translated meshes can have identical positions and different corner UVs, normals or material assignments. A preview that groups them solely by shape can misrepresent the design.

## Decision

Use the same exact translation grouping as instance baking. Compare local geometry, visible edges, smoothing groups, explicit normals, material IDs and surface mapping. Record representative face spans and the start face of each placement in a CPU plan. Stop after 128 prototypes or 20,000 placements. Reject more than a million source triangles. If no data can be shared, keep ordinary Max display.

A second camera transition at three times the wire threshold selects detailed triangles. Apply the same 20% return margin to both transitions and track state per node and view. A user can disable detailed instancing independently by setting GPU detail MB to zero.

Build the middle-level buffers lazily. Copy position, normal and UV streams per corner from the converted mesh and translate copies by their first vertex. Convert V at the hardware boundary only. Check the SDK instance buffer count before publishing any batch. Use the node material or flat wire color. Preserve native wire overlays. Multi/Sub-Object materials, unsupported shader streams and failed preparation use native mesh items. Max owns the evaluated mesh used by snapshots, stack consumers and renderers.

Keep one detailed set per evaluated preview. Replace it when the node, material, color or required streams change. Clear it on downstream mapping or material invalidation. Budget 128 bytes per placement and 76 bytes per unique triangle corner, allowing for position, normal, four maps and an index. This is an admission estimate. The estimate excludes SDK bookkeeping, deferred resource destruction, the native mesh and wire cache.

## Verification

The CPU suite checks the budget boundary and prevents grouping across attribute differences. Max Batch compares map vertices, map faces and material IDs. The [camera workflow](../max2027.md) checks both hysteresis bands, textured pixels against native display, an asymmetric clipped layout, warm buffers, budget fallback and explicit cache clearing. Counters describe buffers and submissions. Host redraw measurements include work outside the GPU.
