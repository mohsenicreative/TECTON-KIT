# 019 • Panel placement and corner joints

Accepted for development v15.

## Context

A sweep is appropriate for flexible cladding. It distorts rigid boards and adds triangles at each path station. Splitting a finished bent mesh would require rebuilding caps, UVs and shading. Restarting a pattern on each leg would change material choices, offsets and influence samples.

## Decision

Keep one developed layout. Detect turns on the treated polyline, reserve the loop seam, then intersect periodic copies of the requested corner gaps with the developed domain. Merge touching intervals. Represent the result as sorted U intervals separate from the boundary vertex budget.

Cut affected procedural panels during final clipping after layer transforms. The prism clipper adds event columns and skips excluded slabs. Captured meshes whose extents cross a joint are omitted whole. A joint separates placement frames but does not reseed a panel. An opening on a single leg leaves its remaining fragments in one frame.

Flexible sweep retains station subdivision. Rigid tangent uses the midpoint tangent, with a bisector at an exact vertex. Flat chord fit maps the U span onto the segment joining the two reference stations. A collapsed chord is invalid. The two flat modes reuse the developed triangles and UVs. Shading follows the mapped geometry.

For a flexible panel remove half the gap on each side of the turn. For square flat ends with nominal inside depth d, gap g and absolute half-turn a, reserve d tan(a) + g / (2 cos(a)) along each leg. This accounts for the offset of the closest inside corners. The estimate assumes straight legs and nominal depth. It cannot guarantee spacing for arbitrary transformations or nearby branches.

## Persistence and consequences

Max parameter block version 15 appends pathBendMode, pathSplitCorners, pathSplitAngle and pathJointMM. Defaults select flexible sweep, splitting off, 35 degrees and inherited spacing. No route, frame or cut cache is serialized. Use a matching workspace module. Older builds and scene migration are unverified.

Sampling and corner treatment affect which turns qualify. Flat boards can stand off a curve, chord fitting can compress textures and large setbacks can consume short runs. See the [path guide](../paths.md) for examples and tests.
