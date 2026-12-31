# ADR 017 • Develop panels in arc length and sweep the finished layout

Accepted for development v13.

A path is an optional input interpretation on the existing modifier. Retaining placement, signed keys, motif selection, transforms and cuts in a developed rectangle keeps them common to planar and curved layouts. One planar polyline defines the route and the remaining local axis defines rise. This deliberately excludes arbitrary mesh parameterization and transport along spatial curves.

The adapter converts Bézier handles in absolute coordinates to local millimetres. Recursive de Casteljau subdivision bounds control-point distance from each chord. The generator treats significant turns, builds cumulative chord lengths, rejects crossings and tests offset spans for local reversal. Stations use adjacent right normals with miter scaling. A closed seam rotates the stations, reserves a joint and trims layer results. The strip width snaps to 0.1 mm and rescales to the physical length.

Physical samples use the bent center. Developed guide segments project to arc length and height. Include the period in cache invalidation. The generator records source face ranges even when viewport guides are disabled. Each triangle crossing a station is split, sharing intersections by original edge and station. Map vertices also retain chart identity. Material IDs follow the source triangle. Smoothing and explicit normals are generated after the sweep. The flat temporary and swept output each have the caller’s payload ceiling. Intermediate maps, station tables, inspection buffers and the host copy are additional memory.

Version 13 adds parameter IDs 82–91 and a fifth rollout. Closed state follows the source. Persist only user settings on the modifier. Existing motif files remain unchanged. The Qt editor previews a draft with the same CPU implementation. No new dependencies or external assets.
