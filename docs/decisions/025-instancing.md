# ADR 025 · Spatially grouped viewport instances

Accepted for development v21. Extends [ADR 024](024-viewport.md).

## Context

The v20 preview uploaded eight positions and 24 indices per box. Even a local change replaced the entire batch. Small camera movements at the threshold could repeatedly swap display modes.

## Decision

Keep the full CPU mesh as the evaluated result. Use the Max SDK ViewportInstancing API and its optimesh import library to instance a unit wire box in Nitrous. Only the Max adapter owns graphics handles. Instance transforms are local to the node. A stable median split on the widest center axis groups the boxes. Stop at 64 boxes per group or a larger limit chosen to keep submissions to 32 groups or fewer.

A modifier retains one previous set of groups. On evaluation, compare each ordered group with its previous bounds at the same slot. Reuse identical buffers and allocate replacements for changed groups. Immutable replacement avoids overwriting transforms still referenced by another evaluated object. Clearing caches or leaving Nitrous drops the retained set. Max may still own live display items.

Derive four inward side planes from viewport rays. Reject a whole group only when its world bounds lie completely outside one plane with a numerical margin. Nitrous handles depth clipping. Hold the distant mode until the projected diagonal reaches 120% of the user threshold. Recent choices are bounded and keyed by node and view. Display failure during instance preparation falls back to the mesh.

Progressive jobs can include copied distribution layers and sampled opening profiles. Match both values again on the host before consumption, alongside the existing revision, time, owner and boundary checks. No bitmap, spline or node handle is resolved on a worker.

## Consequences

There is a trade-off between group submissions and partial reuse. Repartitioning can invalidate neighboring groups. Large groups can cross the view boundary and remain visible. Grouped boxes approximate panels and do not reproduce their materials or cut details. Full detail and rendering keep the original mesh. Validate with the [automated camera and Batch workflows](../max2027.md) and measure navigation independently of geometry construction.
