# 038 · Crease cuts and panel checks

Accepted for development v34. Extends [ADR 037](037-continuity.md).

## Context

Midpoint subdivision can miss a crease at any finite depth. Artists also need to distinguish a narrow joint from a deliberately touching panel and remove small remnants without changing the source pattern.

## Decision

Store shared noncoplanar edges with the prepared chart. In direct, preserved, deformable placement, intersect triangle edges with the supporting line of each relevant fold after regular refinement and before projection. Share geometric intersections by edge index within each cut. Interpolate each map independently per face, inherit material IDs, preserve boundary visibility and rebuild shading after deformation. Consume the existing work and output budgets. Fit offsets at two planes or solve the three independent plane equations at a junction. Fall back to the winning target face for unsupported or unstable intersections.

Append four saved modifier parameters. Both switches default off. Run explicit checks synchronously on complete geometry with probes before conversion, baking or rendering. Use the existing 3D sweep and separating axes with a clearance margin. Compare absolute signed volume against the minimum before resolving conflicts. Keep the earliest survivor in stable minimum-X order. Preserve output order by compacting the surviving face ranges, vertex indices and attributes together. A cancelled or incomplete scan cannot authorize removal. Keep cached generation data independent of this final pass.

## Consequences

A crease may add edges beyond the finite segment. A three-plane solution does not guarantee a valid solid for extreme offsets. The envelope test can overestimate interference around holes, concavities and diagonal corners. A clearance measured on separating axes differs from Euclidean closest distance. Signed volume requires closed, consistently wound geometry. The sweep order favors one side of a layout and does not maximize the number of survivors. Check mode is the review step before opting into removal.

See [fold placement](../direct.md) and [conflict checks](../inspection.md#check-finished-panels).
