# ADR 030 · Partial layouts, bitmap footprints and mesh assembly

Accepted for development v26. Extends [ADR 029](029-spatial-refinement.md).

## Context

A layout can retain useful work even when the full panel set exceeds the memory allowance. Bitmap edits can change a few texels while most panel samples stay identical. The final merge also repeated index adjustment on unchanged geometry. Progressive mesh projection prepared the same acceleration structure twice.

## Decision

Keep ordered candidate slots. A complete cache can traverse its own anchors. For an incomplete cache, enumerate the lattice and borrow only when the original key, ring and anchor match the current candidate and no changed field reaches it. Missing and rejected candidates follow normal generation. Both paths require the existing layout and attribute checks.

Use the same projected bounds and normalized coordinates for bitmap sampling and invalidation. For an unchanged image size and layer configuration, compare luminance bytes and mark changed pixels in a temporary bit vector. Reevaluate the entire layer stack if any of the four bilinear neighbors changed. A new frame, projection, image size or incompatible layer falls back to normal sampling. Retained pixel and segment storage together must fit a quarter of the panel allowance.

Prioritize individual pieces. Within the remaining allowance, store already indexed pages of 256 plain, consecutive pieces. Copy a page only when every immutable piece pointer matches and the first vertex offset is unchanged. Track face ranges independently to keep probes aligned. Do not reuse assembled pages for mapped geometry, edge charts, smoothing data, explicit normals or sampled previews. A failed optional page allocation discards the page set while preserving the validated mesh.

Pass the first projection index to the background ticket by shared ownership. The worker rechecks the target and index settings through the same matching function as the foreground. A miss builds a private replacement. Completed indices are read-only. Release the worker’s reference after projection. Keep full target and ticket checks before accepting the geometry. Drop the panel cache on delivery when its retention estimate is zero or exceeds the current budget.

## Consequences

Retained bytes can rise on large layouts as unused cache space fills. Each Max result still needs complete output arrays. Partial layouts still enumerate candidates. Bitmap reads and byte comparisons still scale with the image size. The [performance guide](../performance.md) records limits and measured results.
