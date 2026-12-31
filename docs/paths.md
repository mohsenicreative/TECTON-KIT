# Follow a spline

Build a curved panel surface using the same patterns and layers as the flat layout. This mode sweeps the layout along a single planar spline. Each panel can bend through multiple segments.

![Circular wall with a helper-driven projection and two materials, rendered in 3ds Max](images/path.png)

## First layout

1. Draw a circle of radius 1,400 mm in the local XY plane. Apply **Tecton Floor**.
2. Open **Spline path** and enable **Follow spline**. Choose **Edit path and corners** and set Height to 1,472 mm. Choose Center alignment.
3. Set panel width to 490 mm, depth to 200 mm, thickness to 110 mm and gap to 12 mm. Width runs along the path. Depth sets the panel height. Thickness extends across the path.
4. Choose Aligned, leave the pattern angle at zero and enable **Fit whole rows and columns** in Repeat and clipping. Move the loop seam to 12% and switch to Top view to see the start.
5. For a test with a bend, replace the circle with an open L-shaped spline. Try Miter, Bevel and Round. The gold line shows the input and coral marks the layout start.

![Offscreen Qt preview of a closed path with rounded corners](images/path-editor.png)

In XY the wall rises along local Z. YZ rises along X and ZX rises along Y. Rotate the node to orient the result. A straight or Bézier path can be open or closed. A second spline in the same object is invalid in this mode. Use [Architectural openings](openings.md) to place windows, doors and separate spline profiles on the developed wall.

## Alignment and corners

Look along the direction of travel with the rise axis pointing up. Right alignment places the nominal panel thickness on the right, Left on the left and Center straddles the path. Positive offsets move right. Reverse swaps travel direction and therefore the sides. Reversing a closed loop keeps the first input knot as the reference before corner treatment. Thickened, scaled or displaced panels can extend beyond the nominal alignment.

Miter uses the intersection of adjacent offset lines. Bevel cuts back both legs by the requested distance. Round inserts a circular fillet. Bevel and Round affect turns of at least 15 degrees in the sampled path and limit each setback to 45% of the shorter leg. Decrease Tolerance to refine curves. A finer tolerance increases the mesh size. Edge finishing controls the individual panel rims separately.

The loop seam moves the starting station by a percentage of the treated path length. Zero and 100% coincide. Closed loops reserve one U joint at the seam and always apply final clipping to the developed rectangle. Other pattern cuts and offsets can widen this opening. Open paths respect the Repeat clipping option.

## Influence mapping

Local U is arc length along the path, V is height and N is signed thickness. Local grids and bitmaps use this flat layout. With **Unwrap local influences**, helper positions and sampled spline endpoints project to their nearest path segment. A closed path wraps distances and uses the short crossing between guide endpoints at the seam. For example, an influence at the start affects panels on either side of the joint. Where the route passes close to itself, the nearest branch can change abruptly.

Turn unwrapping off and use 3D projection to measure distances in the object’s physical space. World mode samples spatial sources in world coordinates. Camera depth uses the bent position. World transforms use a tangent frame at each nominal panel center. The sampled frame is constant for that panel. Local UVs and captured maps travel with the panel and may stretch across wide bends.

## MAXScript

~~~maxscript
(
local wall = circle radius:(units.decodeValue "1400mm")
local panels = TectonFloor followSpline:true pathHeightMM:1472 widthMM:490 depthMM:200 thicknessMM:110 gapMM:12
panels.patternID = 0
panels.fitPanels = true
panels.pathSeamPercent = 12
addModifier wall panels
)
~~~

| Property | Default | Range or effect |
| --- | --- | --- |
| followSpline | false | Enable the path workflow |
| pathHeightMM | 2400 | 0.1–100,000 mm |
| reversePath | false | Reverse travel |
| pathAlignment | 0 | 0 center, 1 left, 2 right |
| pathOffsetMM | 0 | −100,000 to 100,000 mm |
| pathSeamPercent | 0 | 0–100 on a closed loop |
| pathCorner | 0 | 0 miter, 1 bevel, 2 round |
| pathRadiusMM | 100 | 0.1–10,000 mm bevel setback or round radius |
| pathToleranceMM | 0.5 | 0.01–100 mm curve approximation tolerance |
| pathUnwrapped | true | Use developed distances for local helpers and splines |

## Limits and testing

The input must be planar to 0.01 mm, with coordinates within ±100,000 mm. The route allows at most 2,048 sampled points and a treated length of 100,000 mm. Duplicate points, crossings, near reversals and locally folded offsets can return −19. Try reducing thickness or offset, increasing the bend radius or simplifying the curve. Check Overlaps for intersections between distant sections. The local fold check cannot guarantee global clearance. Captured mesh elements are also bent and subdivided. This mode does not conform to an arbitrary mesh or traverse a nonplanar track.

Run ./scripts/test-max2027.ps1 -Test path for automated generation, Scanline rendering and a fresh-process scene reload. The editor screenshot comes from the offscreen Qt test. Max Batch does not exercise the interactive modifier panel.
