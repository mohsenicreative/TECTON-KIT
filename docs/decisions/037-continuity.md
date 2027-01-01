# ADR 037 · Closed joints and folded surfaces

Accepted for development v33. Extends [openings](018-openings.md) and [direct mesh layouts](021-direct.md).

## Context

A closed wall reserves a seam gap before sweeping the flat layout. A cut that crosses this gap would intersect the developed shell. On a folded target, selecting the first face at a shared crease can offset an elevated point to one side. Two islands can also unfold into overlapping regions even when their source geometry is separate.

## Decision

Pass the closed route’s gap to the shared opening validator used by generation and the Qt editor. Apply clearance first. Use the developed width plus the gap as the period and clip each fragment to the inset shell. Insert doors at the lower corners or replace a seam edge span by the interior contour of a window or spline. Reject ambiguous crossings and revalidate the resulting rings. Keep the existing 0.1 mm grid, point limits, slot IDs and opening error. A stepped threshold must have one horizontal edge under both jambs.

For direct unfolding, accept vertical seed faces. Traverse the existing triangle hierarchy and use separating axes to reject positive-area overlaps before publishing the cache. Allow shared edges with a distance tolerance of 1e-8 mm. Bound candidate and hierarchy visits to 32 million. Report one conflicting source pair in transient read-only parameters.

At a sampled crease with unit face normals a and b, the offset direction is (a + b) / (1 + dot(a,b)). Its dot product with either normal is one. Use this rule for aligned, smooth, deformable unfolded geometry, including adaptive error estimates. Fall back to the selected face at complex junctions and when the multiplier exceeds four. Keep map topology in the developed plane and preserve the existing subdivision order.

## Consequences

No new saved controls or dependencies. Sampling cannot capture every crease exactly. A general solid collision solver, automatic chart packing and arbitrary disconnected seam cuts remain outside this change. See [openings](../openings.md) and [mesh conformance](../direct.md) for examples.
