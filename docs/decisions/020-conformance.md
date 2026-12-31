# 020 • Directional mesh conformance

Accepted for development v16.

## Context

A surface can supply position and orientation independently of the layout boundary. A second node lets the existing modifier continue to own a spline footprint and keeps pattern phase, openings, influence coordinates and material choices independent of target tessellation. A selected subset of the target can disambiguate stacked surfaces.

## Decision

The Max adapter evaluates a separate node and converts it to a triangle mesh for the current time. Transform the target from its evaluated space into the owner’s local layout frame, permute the axes and subtract the outline elevation in millimeters. Copy the triangle indices and evaluated face selection. Release temporary conversions on the host side. The CPU generator receives an owned snapshot with no SDK types.

Run the existing planar generator with candidate ranges and postpone shading until after placement. Keep Follow spline and mesh projection mutually exclusive. Build a deterministic median bounding-volume hierarchy over the eligible projected triangles, excluding nearly edge-on and degenerate faces. Bound face count, query work, refinement work and output payload. Search both directions from the layout plane. Minimize absolute depth, breaking ties by input face index. Orient face normals toward positive local N. Optional interpolation uses area-weighted normals from eligible faces at shared indices.

Rigid placement uses one orthonormal frame per candidate centered on its emitted bounds in U and V. Deformable placement subdivides each triangle into four children per level with shared edge midpoints. Independently refine each UV index topology in the same child order and replicate face IDs and boundary visibility. Apply the original height and offset along the chosen normal. Require complete sample coverage for each candidate and publish no partial panel. Recompute shading and update inspection ranges.

## Persistence and diagnostics

Parameter block version 16 appends one node reference and projection settings. Projection defaults off, with rigid mode, normal alignment and smoothing on. Counts are transient and read-only. The target snapshot and spatial index are rebuilt on evaluation. There is no cross-frame cache of host geometry. Manual editor previews remain in layout space. See the [usage and scripting guide](../conformance.md).

## Consequences

The projection supports relief surfaces visible along a single axis. It can skip partially covered boards or bridge a narrow gap between samples. It preserves dimensions in rigid mode but does not preserve geodesic spacing. Multiple-depth diagnostics signal potential sheet changes. Exact face-border clipping, continuous surface traversal, normal discontinuities at custom hard edges and projection-aware layout previews remain separate work.
