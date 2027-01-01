# Architectural openings

[Visual guide](README.md) · [Spline paths](paths.md) · [Repeat and clipping](floor.md#repeat-and-clipping)

Open **Architectural openings → Doors, windows and cuts** on Tecton Floor. Choose **Door**, **Window** or **Spline** to add a cut. Select its row to adjust it or use **Remove**. The preview uses the last evaluated shape. If the editor shows a sample, evaluate the modifier first for actual dimensions. OK stores the list as one edit.

![Offscreen Qt preview showing a door, window and triangular profile in the same wall](images/openings.png)

## Position a cut

Distances are local millimetres. Measure from the lower left of the original bounding box before inset or pattern rotation. On a wall, U runs along the treated route from its developed start and V rises from the base. Moving the seam or reversing the path moves the cuts with those coordinates.

| Control | Effect |
| --- | --- |
| Door | Left / U locates the left jamb. Height measures to the head from V = 0. The threshold stays open through the lower edge. |
| Window | Left / U and Sill / V locate the lower left corner. Set width and height independently. |
| Spline | Click **Pick closed spline in viewport** and pick one closed local XY profile. Its lower left bound moves to U and V. Its editable shape supplies the dimensions. Node position, rotation and scale are ignored. Bézier curves are flattened at 1 mm tolerance. |
| Outer inset | Moves the perimeter inward, including both ends of a developed wall. It can shift the layout origin as the available bounds shrink. |
| Opening clearance | Expands each window, spline profile and existing hole. Widens doors at both jambs and raises the head. Corners use miter intersections. |

For a 4,000 × 2,600 mm wall, try a 900 × 2,100 mm door at U 300 and a 900 × 1,200 mm window at U 1,600 with sill 900. With 10 mm opening clearance the door spans U 290 to 1,210. A 20 mm outer inset leaves its threshold at V 20 and head at V 2,110.

Use **Repeat and clipping → Clip after layer transforms** to keep moved panels out of the openings. Closed paths already use that mode. Whole captured meshes that cross a cut are omitted. The modifier generates the surrounding panels only. Frames and glazing are separate scene geometry.

## Limits

## Cut across the seam

On a closed path, set **Left / U** near the end of the developed wall. A door, window or closed spline extending beyond that end continues at the start. The joint stays empty. Moving the seam moves the opening with the developed pattern. Open paths and flat outlines keep their ordinary bounds.

For a 400 mm loop with a 2 mm joint and no inset, the developed wall spans 398 mm. A 45 mm window at U 380 cuts 18 mm from the end and 25 mm from the start. The intervening 2 mm is already empty. Clearance expands the profile before it crosses the joint. Outer inset can remove more of the span.

Start inside the developed span. Keep the expanded cut narrower than one circuit. Each affected side must have one continuous notch. A spline that enters and exits the same seam edge several times, a point-only contact or a cut that consumes both ends of the sheet can fail validation. Move the seam or simplify the profile. On a sloping opening head the swept side can become nonplanar. The mesh triangulates that side.

## Stepped thresholds and limits

A door needs a horizontal lower edge across its entire width, including clearance. Extra collinear knots along the sill are allowed. On stepped walls, place each jamb on the same step. The head still measures from the original lower datum, so the clear height is smaller on a raised step. A jamb that straddles two levels is rejected.

Adjacent openings cannot touch, overlap or nest. Boundary coordinates round to 0.1 mm. Aggressive offsets that reverse an edge or produce invalid rings are rejected. There are 16 slots and a combined limit of 128 boundary points including the shell and existing holes. Status −20 indicates an invalid opening, missing profile or incompatible clearance. Reduce clearances or simplify the shape. A deleted profile can be replaced by picking again.

## MAXScript

The opening tabs are one-based. Assign a closed shape node to openingNode for type 3. Clear unused references explicitly when scripting. The UI clears removed references.

~~~maxscript
(
local wall = rectangle width:(4000 * units.decodeValue "1mm") length:(2600 * units.decodeValue "1mm")
local panels = TectonFloor boundaryClearanceMM:20 openingClearanceMM:10
addModifier wall panels
panels.openingUMM[1] = 300
panels.openingWidthMM[1] = 900
panels.openingHeightMM[1] = 2100
panels.openingType[1] = 1  -- 0 off, 1 door, 2 window, 3 spline
panels.openingUMM[2] = 1600
panels.openingVMM[2] = 900
panels.openingHeightMM[2] = 1200
panels.openingType[2] = 2
)
~~~

Run ./scripts/test-max2027.ps1 -Test openings to check clearances, overlap recovery, live profile edits, curved geometry, draft rendering and scene reload.

With [corner splitting](paths.md) enabled, a window and a corner joint can cut the same panel. Fragments on one side of the joint share a placement frame in both flat modes. A window alone does not force the panel to turn a corner. Enable splitting to follow both legs of a sharp elbow.
