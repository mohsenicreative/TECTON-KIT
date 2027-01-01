# ADR 007 • Stable placement keys and selectable patterns

Accepted for Tecton Pattern parameter block version 3. Supersedes the gallery and distribution planning items of [ADR 006](006-patterns.md).

Keep the existing class, block and field IDs 0–9. Append patternID (10), patternSeed (11), densityPercent (12) and heightVariationPercent (13). The default pattern ID -1 resolves the legacy stagger flag. Selecting a thumbnail writes an explicit ID 0–3 in one undo operation. Returning to -1 restores the old flag. Never reuse a published ID. Keep defaults at seed zero, full density and no height variation. V3 scenes require the updated binary.

The SDK-independent [distribution functions](../../include/tectonkit/generators/distribution.hpp) take signed row and column indices relative to the pattern origin. The generator finds the first intersecting lattice range with signed modular arithmetic. A row shift is evaluated before column assignment. Recomputing an interior hole cannot renumber the remaining candidates. Moving the outer minimum moves the entire lattice.

Use fixed-width unsigned mixing of seed and signed lattice keys with separate channels for row displacement, occupancy and height. Density compares a 0–99 sample against the percentage. Maximum height reduction in ticks is floor((thickness ticks − 1) × variation / 100). Every fragment of a candidate shares the same sample. Count and emission replay the same decisions. Skipped candidates still consume the work limit. Preserve the mixer and channels for these IDs. Tests pin signed-key results.

Native owner-drawn buttons use the same row-shift function on a small, fully occupied schematic. This keeps bonds legible when the actual density is low. Offscreen tests check ID mapping, rendering, highlight and seed sensitivity. They do not check the Max event loop.

A future influence adapter can supply immutable local samples to the distribution stage before clipping. Object, image and spline fields, mesh fitting, per-panel rotation and scaling require separate contracts for coordinates, dependency invalidation, overlap and recovery.
