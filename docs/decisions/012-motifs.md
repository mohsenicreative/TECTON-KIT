# ADR 012 · Portable pattern cells and snapshot geometry

Accepted for v8.

## Context

A user-authored pattern must survive scene transfer and source deletion. Built-in IDs and the repeat and distribution settings in existing scenes must remain stable.

## Decision

Reserve pattern 20 for an embedded motif. Append parameter 53, motifData, as a nonanimated string. Keep the 20 stock patterns and legacy selection intact. Apply a valid draft and its ID in one undo transaction. Switching to a stock layout retains the draft. Empty or malformed data only blocks generation in motif mode.

Keep dimensions, stable IDs, unit-box geometry and repeat enumeration in standard C++20. Use Qt for the editor and versioned JSON codec. Max supplies a temporary triangle conversion on its host thread. Copy vertices, triangle indices and visible edges, then release any owned conversion. Store no reference to that node. Evaluate from the scene string without disk access. Presets use the [same data contract](../motifs.md) and atomic file replacement.

## Consequences

Snapshots increase scene size and need recapture after edits. Element IDs keep variation stable when siblings are removed. A projected box test can omit a mesh whose actual triangles fit. This conservative policy preserves open and disconnected geometry without requiring a solid Boolean operation. Panel clipping still handles boundary fragments. Scene references, material graphs, distribution layers and repeat settings remain outside the file. A future incompatible format requires explicit migration and regression fixtures.
