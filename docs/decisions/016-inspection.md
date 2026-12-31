# ADR 016 • Observe placement and keep preview work separate

Accepted in v12.

An optional Inspection records nominal centers, the requested slot’s layer decision and the generated triangle ranges. The same sampling function drives generation and color. The inspection is scratch data. Consume it after a successful result, or show rejection markers for an empty result. Never publish partial geometry. A separate bounded sweep tests pairs against face and edge axes. It reports possible intersections without changing placement.

DistanceCache stores up to 8,192 projected locations per slot, keyed by projected coordinates with a snapshot of source segments, frame, projection and world mode. Raw distances survive radius, chance and falloff edits. A moved guide or frame replaces the entry. Full entries compute further misses directly. The generator still charges worst-case guide work. Qt owns one cache per preview. Each Max evaluation takes exclusive ownership of the previous cache via an atomic exchange and publishes its replacement. No SDK references are retained in the cache.

Max draws a bounded, immutable stroke snapshot via modifier Display and GetWorldBoundBox. This keeps guide geometry out of mesh conversion, rendering and persistence. Concurrent or instanced evaluations can replace the last snapshot. The handle guard prevents applying it to another node. Adaptive wireframes and manual mode only affect the Qt dialog.

Parameter block version 12 adds IDs 75–81. V joint, percentage offset, fit and guide slot are persistent. Stroke count, pair count and cache hit count are transient. Motif files are unchanged. Independent spacing uses rectangular row placement. Fit chooses a nearby whole count on each axis, fixes the requested joint and divides the remaining length between panels. This preserves the input dimensions as targets and allows small size changes. Intrinsically interlocking layouts keep their original pitch.
