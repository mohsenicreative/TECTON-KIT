# 039 · Finite folds and finished panel checks

Accepted for v35. Extends [ADR 038](038-panel-precision.md).

## Geometry

Insert each crease endpoint that lies strictly inside a projected face using barycentric coordinates. Interpolate each UV channel with the same weights. Clip edge crossings to the shared segment and reuse intersection indices across geometric neighbors. Preserve per-face seams, materials and visibility. Endpoint insertion and splitting consume the projection work and output budgets.

Keep up to twelve distinct incident normal directions. For two planes, use the existing miter. For three or more, minimize the sum of squared errors of the unit offset equations. Solve the symmetric three-variable normal equations only for full-rank systems and limit the length of the result to four. Fall back to the selected face on overflow, singularity or excessive displacement. An incompatible corner trades exact thickness for one connected vertex.

## Inspection

Keep envelope checks for lightweight previews. Explicit checks use the same X sweep and axis-aligned rejection before comparing triangles. Test strict edge crossings and, for positive clearance, vertex-to-face and edge-to-edge distance. Sample signed solid angles for containment, including points just inside coincident skins. This avoids treating every opening as occupied. Work is bounded and cancellable. An incomplete check cannot authorize compaction.

Count each panel with a strict internal crossing once. Share the red conflict marker and expose a transient count through MAXScript. A self-intersection alone does not authorize deletion. The stable removal order and stored controls are unchanged.

## Limits

The narrow phase can require quadratic work. Containment assumes closed, consistently wound meshes. Floating-point samples and strict crossings leave ambiguous contacts, triangle-boundary coincidences and coplanar self-overlap unresolved. There is no certification or automatic repair. See [inspection](../inspection.md#check-finished-panels) and [direct placement](../direct.md#continue-a-pattern-around-a-fold).
