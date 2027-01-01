# ADR 044 • Viewport editing and projected drafts

Accepted for v41. Extends [ADR 043](043-draft-preview.md) to direct and projected mesh inputs.

## Context

A planar draft cannot show which panels land on a selected, sloping surface. Dragging the layout or a falloff distance should preserve the existing Apply, Cancel and undo behavior.

## Decision

Keep viewport input in the Max adapter. While explicitly armed, the tool subclasses the active viewport window. It maps physical client pixels to a world ray through ViewExp and intersects the ray with the local editing plane. A hit on the origin moves U and V. The ring edits rotation or one influence distance. The tool captures the mouse for the drag and releases it at the end. Other input continues to Max. The editor owns the tool and releases the window binding when finished.

Publish handle lines separately from the sampled draft. Reuse the same dialog fields and commit paths for typed edits and pointer movement. A target check protects the original modifier and frame. Layer previews track the revision after each successful Apply.

For a mesh input, share an immutable evaluation snapshot with the preview. Limit retained targets to 250,000 vertices and 250,000 triangles. Run the existing CPU conformance function with the captured projection settings. Leave SDK objects, window messages and drawing outside the geometry library.

## Consequences

The interaction plane stays fixed while the preview follows a slope. A nearly parallel ray cannot start a drag. The influence ring measures a scalar distance in the surface frame. A spline ring uses its first guide point and does not depict the entire falloff field. Projection adds UI-thread work and retains mesh data until the snapshot is released. Larger targets use the source preview. No scene parameters or binary dependencies outside the Windows platform were added.
