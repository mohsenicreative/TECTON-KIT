# ADR 011 • Repeat cycles and clipping transformed panels

Accepted for development in v7. Extends [ADR 009](009-polygon.md) and [ADR 010](010-layers.md).

## Placement

Keep the existing pattern IDs and signed lattice keys. Reserve IDs 12–19 for Fifth bond, Paired rows, Wave bond, Triple weave, Quad weave, Diamond, Triangles and Cross split. Weaves use the strip index within each block. Split cells use twice the column plus the triangle index. The geometry library and both Qt previews call the same placement code.

A cycle is independent of the selected preset. Choose a signed address from row, column, sum or difference, add the phase, and use Euclidean modulo to select a step. Each step has a U/V/N increment multiplied by its index, an individual correction and an omission flag. Rotated pattern axes define U/V. N changes the base elevation. Fields sample the shifted center before the layer stack. Random choices remain keyed to the original address.

Project the target search box into lattice space. Union the inverse-translated boxes of the enabled repeat steps. For final clipping also bound transformed reach with the panel radius, maximum per-axis scale, translations and upper bounds on world basis and inverse norms. This includes panels entering from outside. Conservative bounds may reach the 65,536 candidate limit even when few panels survive. Keep the existing work and payload limits.

## Persistence

Retain the modifier class ID and fields 0–45. Append the following static parameters to block 7.

| ID | MAXScript name | Value |
| --- | --- | --- |
| 46 | repeatCount | 0 disables the cycle, 1–16 sets its length |
| 47 | repeatAxis | 0 row, 1 column, 2 sum, 3 difference |
| 48 | repeatPhase | Signed step offset |
| 49 | repeatStepMM | Point3 increment |
| 50 | repeatExtraMM | 16 Point3 corrections |
| 51 | repeatOmit | 16 integer flags |
| 52 | clipAfter | Boolean, false by default |

An older scene keeps its previous evaluation path. Decreasing the cycle length preserves hidden entries. The modal Qt editor edits a copy and applies its result in one Max undo hold. Script indices are one-based. The first cycle step is zero.

## Geometry

The default path clips each placed footprint before posing the extruded solid. With final clipping enabled, intersect a convex posed prism with the boundary extended along the surface normal. Simply cropping the transformed base leaves tilted tops outside the outline.

Project all prism edges, including internal ridges. Extend the strip sweep with projected edge crossings. Between events the edge order is fixed. Split spans at ridges, share strip endpoints and evaluate the vertical lower and upper plane constraints at each vertex. Join coincident heights at silhouettes, emit side faces along exposed cuts and preserve crease visibility using the supporting plane sets. Minimum cut measures each clipped component along the first noncollapsed projected base edge and its perpendicular.

For a projected box separated from every boundary edge, parity is constant throughout the box. Reject exterior boxes. With zero minimum cut, emit an interior prism directly using a convex fan. Otherwise use the sweep. The output remains a set of independent solids. Inter-panel overlaps are allowed. As elsewhere, very thin features may fail the precision checks at conversion.

## Verification

The procedural CPU suite checks signed indexing, phase, omitted steps, translated candidates, analytical cut volume, edge pairing, hole containment and repeated evaluation. The Qt suite checks preview changes, invalid values, acceptance, reset and cancellation. The [Batch fixture](../../tests/max2027/repeat.ms) tests all presets with compound transforms, undo, render coverage and a separate reload process. See the [usage guide](../pattern.md#repeat-and-clipping).
