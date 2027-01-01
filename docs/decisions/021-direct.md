# 021 • Direct mesh layouts, clipping and prepared surfaces

Accepted for development v17.

## Context

The same pattern can start from an evaluated mesh or a spline. Sampling alone can bridge holes, lose edge panels and stretch joints along slopes. Rebuilding the projection index for every panel edit is costly on dense surfaces.

## Decision

Use the existing Tecton Pattern class with the SDK deformable object input contract. Inspect the input class at evaluation. Retain the shape branch and accept geometry convertible to TriObject. Consume geometry, topology, selection and subobject channels. Snapshot direct input from the stack in object space without evaluating its owner recursively. The external target branch continues to transform a separate node. Conversion temporaries stay in the adapter.

The generator uses an empty input boundary to request direct layout bounds. It orients eligible projected triangles consistently, cancels opposite shared edges and traces the remaining rings. Reject nonmanifold edges, ambiguous loops, crossing boundaries and conflicting nesting. Keep a second, bounded mask independent of the original spline and opening limits. The prism sweep inserts events at panel, outline and mask intersections. It intersects ordered interior spans in each column before emitting closed components. This preserves holes and separate islands without restarting the pattern.

For physical spacing on a direct sheet, form a local orthonormal frame on the first face and traverse welded neighbors. Each adjacent third vertex has two possible positions at its distances from the shared endpoints. Choose the side opposite the previous triangle. Reject closure differences above 0.00001 mm and non-isometric frames. Map panel samples through the resulting triangle frames. This preserves lengths on the developed surface. It requires a consistent unfolding without overlapping charts. Material and UV coordinates follow the generated layout.

In adaptive mode each candidate has its own refinement level. Compare mapped and interpolated edge midpoints on both sides and rims. Apply a common split to the panel to avoid cracks within its indexed topology. An error threshold is a sampling criterion, with no global guarantee between samples. Time and memory limits still apply.

## Persistence and lifetime

Version 17 appends clipTargetBoundary, adaptiveProjection, projectionToleranceMM, preserveSurfaceJoints and projectionGuides. Defaults retain the v16 spline behavior. projectionCacheHit and projectionRefined are transient. Geometry snapshots, lookup trees, unfolded frames, masks and diagnostic marks are never serialized.

Each modifier holds one prepared target. Match vertex positions and triangle indices exactly and compare selection when active, normal settings, unfolding and clipping modes. Evaluation takes the shared pointer by atomic exchange. The prepared lookup data are read-only after construction. Work counters, probes and output meshes are local to the call. Concurrent evaluations can build separate targets. Changing an input invalidates reuse through the snapshot comparison. This avoids reliance on mutable SDK mesh pointers or hash equality.

## Consequences

The direct modifier outputs panels only. Geometry beyond the perimeter is trimmed in layout space before projection. Custom captured meshes use whole-element rejection. Joint fitting cannot unroll general double curvature. Fine features may require additional samples. The preparation cache still requires converting the target and comparing arrays, and can retain the latest large mesh for the modifier lifetime. See [Direct mesh layouts](../direct.md) for user controls, recovery and limits.
