# ADR 043 • Keep modeless pattern drafts separate from scene evaluation

Accepted for v40.

## Context

Artists need to compare cuts in the viewport while editing patterns. A modeless window lets them change a modifier, undo an edit or scrub the timeline before accepting the draft. Writing parameters on every pointer move would also trigger repeated scene evaluation and complicate undo.

## Decision

Keep the draft in the Qt editor. Let the adapter borrow preview geometry for the duration of a synchronous callback. The Max adapter copies at most 8,192 visible edges into a separate immutable snapshot. The modifier display callback draws that snapshot in the evaluated node's local coordinate system at the captured time. Regular diagnostic guides resume when the draft closes. No SDK object enters the generator.

Check the animation handles, modifier revision and frame at submission. The editor also watches for stale drafts so it can offer an explicit discard and reload action. Influence Layers retains its row comparison because it supports multiple commits in one window. Layout Studio writes only changed fields inside a single hold.

## Consequences

The committed mesh stays visible. The wire can omit details or disappear if generation fails. A display callback count verifies host submission, while output pixels depend on the viewport driver. Direct and projected meshes need a separate preview of projection before they can use this mechanism. The transient line and draw counters carry no scene state.
