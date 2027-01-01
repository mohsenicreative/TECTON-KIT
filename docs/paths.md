# Follow a spline

[Visual guide](README.md) · [Openings](openings.md) · [Influence mapping](#influence-mapping)

Build a curved panel surface using the same patterns and layers as the flat layout. Use a single planar spline and choose whether each panel should bend or stay flat.

![Circular wall with a helper-driven projection and two materials, rendered in 3ds Max](images/path.png)

## First layout

1. Draw a circle of radius 1,400 mm in the local XY plane. Apply **Tecton Pattern**.
2. Choose **Placement → Follow Path**. Open **Path & Corners** and set **Wall Height** to 1,472 mm. Choose Center alignment.
3. Set panel width to 490 mm, height to 200 mm and thickness to 110 mm. Set **Layout & Joints → Joint** to 12 mm. Width runs along the path. Height sets one course. Thickness extends across the path.
4. Choose Aligned, leave the pattern angle at zero and enable **Fit whole rows and columns** in Repeat and clipping. Move the loop seam to 12% and switch to Top view to see the start.
5. For a test with a bend, replace the circle with an open L-shaped spline. Try Miter, Bevel and Round. The gold line shows the input and coral marks the layout start.

![Path editor with panel placement and corner joint controls](images/path-editor.png)

In XY the wall rises along local Z. YZ rises along X and ZX rises along Y. Rotate the node to orient the result. A straight or Bézier path can be open or closed. A second spline in the same object is invalid in this mode. Use [Architectural openings](openings.md) to place windows, doors and separate spline profiles on the developed wall.

## Panel placement

In **Placement → Follow Path → Path & Corners**, choose **Panel placement**. The gold line in each diagram represents the path. The teal profile shows how the panel follows it. The **Corners** menu illustrates the miter, bevel and round transitions.

| Mode | When to use it | What happens on a bend |
| --- | --- | --- |
| Flexible sweep (default) | Continuous curved cladding | Faces subdivide at path stations. Finer curve tolerances add triangles. |
| Rigid tangent | Fixed-size boards and captured objects | Each piece keeps its dimensions and follows the tangent at its midpoint. Long panels can stand away from the curve or overlap. |
| Flat chord fit | Faceted walls with joints aligned to the path | A straight panel connects its end stations on the reference path. Width adjusts to the chord. Height and thickness stay unchanged. UVs follow the original layout, so the texture can compress horizontally. |

![Flat chord placement around a circular wall with a window, rendered in Max Batch](images/bending.png)

To make two square-ended boards at an elbow, draw a right angle, choose **Miter** and **Rigid tangent**, then turn on **Split panels at corners**. Set **Minimum turn (deg)** to 35 and **Corner joint (mm)** to 12. A board spanning the turn becomes two pieces with a 12 mm clearance at the inner faces for the nominal thickness. The outer gap will be wider. A zero override inherits the panel gap. Flexible sweep measures the gap along the developed path.

The threshold applies after curve sampling and corner treatment. A rounded corner may have no qualifying turn. Lower thresholds can split at many sampled points. Look at the joint count in the preview. Neighboring cuts merge and may consume short runs. Each source panel keeps its placement choices and counts once even if cut into several pieces.

## Alignment and corners

Look along the direction of travel with the rise axis pointing up. Right alignment places the nominal panel thickness on the right, Left on the left and Center straddles the path. Positive offsets move right. Reverse swaps travel direction and therefore the sides. Reversing a closed loop keeps the first input knot as the reference before corner treatment. Thickened, scaled or displaced panels can extend beyond the nominal alignment.

Miter uses the intersection of adjacent offset lines. Bevel cuts back both legs by the requested distance. Round inserts a circular fillet. Bevel and Round affect turns of at least 15 degrees in the sampled path and limit each setback to 45% of the shorter leg. Decrease Tolerance to refine curves. A finer tolerance increases the mesh size. Edge finishing controls the individual panel rims separately.

The loop seam moves the starting station by a percentage of the treated path length. Zero and 100% coincide. Closed loops reserve one U joint at the seam and always apply final clipping to the developed rectangle. Other pattern cuts and offsets can widen this opening. Open paths with corner joint cuts also force final clipping after layer transforms. Otherwise they respect the Repeat clipping option.

## Influence mapping

See [Cut across the seam](openings.md#cut-across-the-seam) to position a door or window across the joint.

Local U is arc length along the path, V is height and N is signed thickness. Local grids and bitmaps use this flat layout. With **Unwrap local influences**, helper positions and sampled spline endpoints project to their nearest path segment. A closed path wraps distances and uses the short crossing between guide endpoints at the seam. For example, an influence at the start affects panels on either side of the joint. Where the route passes close to itself, the nearest branch can change abruptly.

Turn unwrapping off and use 3D projection to measure distances in the object’s physical space. World mode samples spatial sources in world coordinates. Camera depth uses the bent position. World transforms use a tangent frame at each nominal panel center. The sampled frame is constant for that panel. Local UVs and captured maps travel with the panel and may stretch across wide bends.

## MAXScript

~~~maxscript
(
local wall = circle radius:(units.decodeValue "1400mm")
local panels = TectonPattern followSpline:true pathHeightMM:1472 widthMM:490 depthMM:200 thicknessMM:110 gapMM:12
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
| pathBendMode | 0 | 0 flexible sweep, 1 rigid tangent, 2 flat chord fit |
| pathSplitCorners | false | Reserve joints at qualifying turns |
| pathSplitAngle | 35 | 1–170 degrees |
| pathJointMM | 0 | 0 inherits panel gap, otherwise 0.1–10,000 mm |
| pathUnwrapped | true | Use developed distances for local helpers and splines |

## Limits and testing

The input must be planar to 0.01 mm, with coordinates within ±100,000 mm. The route allows at most 2,048 sampled points and a treated length of 100,000 mm. Duplicate points, crossings, near reversals and locally folded offsets can return −19. Try reducing thickness or offset, increasing the bend radius or simplifying the curve. Check Overlaps for intersections between distant sections. The local fold check cannot guarantee global clearance. Corner clearances assume straight adjacent legs and nominal panel thickness. Rotations, offsets, variable thickness and nearby runs can reduce the actual gap. Captured mesh elements crossing a reserved joint are omitted whole. Use Rigid tangent to preserve the shape of the remaining meshes. This mode does not conform to an arbitrary mesh or traverse a nonplanar track.

Run ./scripts/test-max2027.ps1 -Test path and ./scripts/test-max2027.ps1 -Test bending for automated generation, Scanline rendering and a fresh-process scene reload. The editor screenshot comes from the offscreen Qt test. Max Batch does not exercise the interactive modifier panel.

## Reusing curved panels

For repeated local edits, use **Full** and a positive **Panel cache MB** allowance. Check `sweptPanelsReused` on the modifier to see how many panels bypassed bending and shading. Retention depends on spare memory after the flat panels and assembly pages. An unchanged path can reuse flexible, rigid and chord placement. Moving a knot, changing the bend mode or changing the edge finish invalidates the finished panels.

The modifier always checks the route against the current panel depths. Sampled passes do not store a second set of bent panels. See [memory controls](performance.md#workers-and-memory).
