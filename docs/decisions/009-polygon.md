# ADR 009 • Polygonal panels and a searchable library

Accepted for Max parameter block 5. Keep the TectonPattern class and IDs 0–24. Append animatable patternAngle (25) in degrees with default zero. Append diagonal (8), herringbone (9), chevron (10) and hexagon (11). Load v5 before opening its scenes. The original aligned and staggered mapping still applies for patternID -1.

## Geometry

Preserve the orthogonal cell path for existing zero-angle layouts. For general straight polygons validate the snapped input with 64-bit integer orientations, segment intersections and ray containment. Use the same one-root and disjoint-hole limits. Project the local bounding rectangle through the inverse rotation to bound placement. Rotate each convex candidate into the fixed boundary frame and sample fields at its center. Herringbone uses perpendicular boards translated in pairs. Chevron has sloped sides and mitered ends. Hexagons use a triangular center lattice. The diagonal preset adds 45 degrees.

The [clipper](../../src/core/clip.cpp) sweeps vertical strips between panel and boundary vertices and edge crossings. In each strip intersect the panel interval with even-odd interior intervals. Split neighboring sides at all shared endpoints before triangulation. Match opposite edges, classify connected components, filter minimum cuts in panel coordinates and extrude only perimeter walls. The intersection stage uses doubles with a 1e-7 mm merge tolerance. Thin intersections and extreme scales need caution. This is not an exact-arithmetic Boolean library. A failed host conversion keeps the source shape.

[Clipper2 triangulation](https://angusj.com/clipper2/Docs/Units/Clipper.Triangulation/_Body.htm) is an alternative for broader polygon operations. For the present convex panel and simple-ring domain the bounded strip algorithm keeps the standalone build dependency-free. No vendor code was imported or benchmarked. The polygon path limits work to 65,536 placements including margin candidates, 16 million sweep cost units and 8,388,608 field checks. The 64 MiB budget counts emitted vertex, triangle and visibility payloads. Scratch space, vector capacity and host copies are additional.

## UI and persistence

Use a Qt 6.8.3 Widgets icon view with a name filter, current selection and explicit accept/cancel. Only the host target and offscreen test link Qt. Max supplies the runtime. Keep native parameter maps for spinner, picker, undo and animation behavior in three collapsible rollouts. The catalog uses stable IDs, so adding a pattern requires no additional rollout space. The offscreen test uses a standalone Qt process and does not establish interactive Max behavior. Review the [Qt 6.8 licensing terms](https://doc.qt.io/qt-6.8/licensing.html) before distribution. No Qt binaries are packaged.
