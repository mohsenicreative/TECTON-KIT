# ADR 045 • Capture layout targets and keep handles in their editing frame

Accepted for v42. Extends [ADR 044](044-viewport-authoring.md).

## Context

The active modifier can be shared by several nodes. Editing all selected nodes independently could apply the same delta repeatedly. Changing the selection while a modeless editor is open can also redirect an edit unintentionally.

## Decision

Layout Studio starts with the active modifier. Other targets enter the transaction only through explicit selection capture. Read the top object-space modifier of each selected node, store node bindings and deduplicate modifier handles. Capture the parameter block identities, revisions, frame, original U/V coordinates and angle. Store no borrowed scene pointers across UI events.

Recheck the bindings and values before applying. Compute each destination using either the reference values or the change from the reference baseline. Reject the group if any target is stale or any value is out of range. Use one Max hold and cancel it on a failed write. Only the reference modifier supplies preview geometry.

Keep handle coordinates in the selected surface or world plane. Transform pointer rays and displayed strokes consistently. For a projected layout, fit the editing plane to the nearest eligible triangle under the origin. Use a fixed plane during a drag. Limit the displayed layout radius relative to view width and retain physical distances for influence rings.

The viewport heatmap shares the editor’s weight readings and colors. Sample up to 512 probes with at most 16 segments per probe. The host copies the resulting segments before the draft expires.

## Consequences

All instances of a captured modifier reflect the change. Matching fields on differently transformed objects does not imply a common world origin. The selection, scope and tool state are transient. No parameter migration is needed. A change in slope can move the displayed handle as the origin crosses a face boundary.
