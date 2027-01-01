# ADR 036 · Nonmodal layer edits and source recovery

Accepted for development v32.

## Context

A distribution draft can outlive an undo, an external parameter edit or a timeline change. Applying the entire draft could overwrite new scene values. A missing bitmap can also return placeholder pixels.

## Decision

Read the ordered layer values, reference handles and bitmap paths when the editor opens. Compare the snapshot and frame before each write. After a successful transaction, read the committed values back from Max to account for storage precision. Leave conflicting drafts open. Reload closes the draft and resolves its target again using the current frame.

Resolve file-backed bitmaps through the host before requesting pixels. Keep error −14 for layer evaluation failures. A transient one-based slot is set when a specific layer fails to resolve. Shared modifiers report the most recent evaluation. Keep per-node transforms and sampled animation in the current evaluation context. No scene format change is required.

## Limits

Conflict detection covers editor-visible layer data. A bitmap replaced in place, animated source contents or a changed target shape may affect output without changing the snapshot. Explicit reload discards pending changes. Other editors retain their existing commit behavior. The [host verification guide](../max2027.md#placement-and-layer-editor-automation) describes the test process.
