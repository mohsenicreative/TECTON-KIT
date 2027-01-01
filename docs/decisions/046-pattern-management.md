# ADR 046 • Separate portable layouts, scene links and selection previews

Accepted for v43. Extends [ADR 045](045-selection-and-handles.md).

## Context

A designer may reuse the spacing from one project, align several sections of a wall, or drive those sections with one guide. These operations have different lifetimes. A file cannot safely identify arbitrary objects in a second scene. One shared Max modifier also cannot hold independent offsets for every instance.

## Decision

- **Exchange values.** The Qt adapter writes `tecton.layout.1` JSON through QSaveFile. Read into a draft, bound the file to 4 MiB, validate the dimensions, distribution, repeat and any embedded motif, then replace the portable fields. Keep object references, layers, projection, openings and surface finishes in the scene. Saving a file is independent of Max Undo.
- **Copy once.** Retain modifier identities, block handles, revisions, frame and node bindings. Validate before applying, deduplicate modifier writes and use one Max undo transaction. Match or offset the origins and angles. Copy any selected additional parameter groups as absolute values. Loading a preset replaces those groups on the reference when applied.
- **Link explicitly.** Parameter block version 21 adds `layerSource`, a node reference. Resolve its topmost Tecton Pattern and require local layers on that source. Check the reference graph before linking. Evaluate the layer snapshot in the follower frame. Retain the follower’s local rows so unlinking can restore them. The link follows the node and therefore depends on its stack order.
- **Align in plane.** Transform each input bounding box minimum into world space. Express the difference from the destination corner to the reference corner in the reference axes in millimeters. Rotate it by the negative pattern angle, including the diagonal preset rotation, and add it to the reference U/V. Add the signed angle of the reference U axis in the destination frame to the reference rotation. Require separate modifiers, matching normals, equal uniform in-plane scale and Fit off. Validate the resulting parameter ranges before writing.
- **Sample previews.** Keep scene access and the viewport callback on the host thread. Retain world-space segments and validated targets for display. Resolve separate input outlines when a modifier has several instances. Sample at most 16 objects, with a 128-panel preview limit, 8 MiB generation budget and at most 1,024 wire segments per object. Clear the callback on refresh, scope change and editor exit.

## Consequences

Selection size and preview count can differ. Unsupported instance targets can still receive valid edits. The overlay omits finishes and cannot certify final cuts or visibility. The layout grid can continue across a seam while locally sampled influences or boundary rules differ. The operation does not merge meshes. No file or host dependency enters the core.

[Workflow](../pattern.md#edit-several-objects) · [Automated checks](../max2027.md)
