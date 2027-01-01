# ADR 010 • Distribution layers and scene compatibility

Accepted for development in v6.

The CPU generator evaluates an ordered stack of at most 16 weighted operations. Geometry, source sampling, presence and transforms have separate contracts. Max owns node and map references. It snapshots world-space guides and the target frame in millimetres, camera position and direction, and grayscale image data at evaluation time. Qt edits plain data in a modal draft. No Qt object, Max handle or bitmap path reaches the generator.

Keep the class ID and parameters 0–25. Add fixed ParamBlock2 tabs 26–45. Slot plus one identifies a row. Sorting uses order then slot, so moving a row preserves its random streams. A duplicate gets an independent slot. Deletion clears references and frees the slot for reuse. This trades unbounded lists for bounded storage and avoids keeping variable-length reference tabs aligned across undo. Numeric layer controls are static in v6. Referenced nodes can animate.

Keep earlier fields as a compatibility stage. Their signed integer sampled heights, mixed strengths, controller tracks and references stay on the original parameters. Translating them to new rows would lose the old rounding and selection semantics. Read through the existing block and show a legacy indicator in the editor. No scene rewrite on load. A v6 scene should be edited with v6 or later.

Clip and filter the original footprints before posing whole solids. This preserves the cut geometry and handles arbitrary tilts with the same algorithm. A translated piece can cross an opening. Enforcing a final footprint would require expanded enumeration, intersection of transformed solids, and a new cut policy. Do not silently change the pose policy in future scenes.

Only stacks with active operations require the polygon path. Muted and zero-chance rows skip source evaluation. An unavailable active source returns a diagnostic. World transforms use the inverse target basis and include its scale and reflection. Camera depth uses an explicit scene camera, independent of the viewport.

See [layer controls and limits](../distribution-design.md) and [automated tests](../pattern.md#verification).
