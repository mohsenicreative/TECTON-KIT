# ADR 006 • Share panel patterns across surface orientations

Accepted for the second parameter block version.

Treat floors and facades as uses of the same panel layout. Preserve the existing TectonPattern class ID, script name, reference 0, block 0 and field IDs 0–4 from [ADR 005](005-pattern.md). Append originUMM (5), originVMM (6), minimumCutMM (7) and patternPlane (8). All default to zero. Field 9 is the read-only transient lastEvaluation integer. New files require the updated plug-in. Keep the grid unchanged.

The Max adapter cycles local axes XY, YZ or ZX to a right-handed U/V/normal frame. Node rotation can place that frame in any world direction. PanelPattern uses physical distances in this frame. Signed offsets move the entire infinite lattice relative to the lower bounds. Row parity follows the lattice origin. Classify edge-connected clipped components by their two bounding spans before extrusion. This keeps narrow subdivisions introduced by unrelated holes from causing false removals. Filtering leaves voids and does not guarantee a minimum neck width or automatically rebalance border tiles.

Evaluation publishes a transient result per modifier. Only the dialog thread updates the status and schematic preview. Avoid holding host objects or image handles in the geometry library.

## Extension sequence

1. Establish stable pattern IDs and a selectable preview gallery. Map existing stagger values to aligned and half-bond presets. Separate candidate placement from clipping and mesh creation when introducing the next placement model.
2. Add an explicit plane frame for oblique splines. Test handedness, mirrored transforms and round trips before fitting mesh faces. Curved targets require a separate mapping and distortion policy.
3. Give each candidate a stable signed row and column key. Start with seeded density and height distribution. Snapshot a spline or object distance field, then an image sampled in pattern coordinates. Define falloff, remapping, combination order, missing-source defaults and dependency invalidation. Test deterministic replay and cycle rejection. Do not let worker threads query Max nodes or textures.
4. Use the same placement evaluator for previews and production. Keep candidate budgets, hole clipping and minimum cuts active after any influence that changes geometry.
