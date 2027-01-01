# Direct mesh layouts

[Visual guide](README.md) · [Project a spline](conformance.md) · [Large layouts](performance.md)

Apply **Tecton Pattern** directly to a mesh. The modifier reads the evaluated triangles below it in the stack. You can also use [a spline and a separate target](conformance.md) to control the layout footprint independently.

![Scanline render of the direct mesh test with panels crossing a roof ridge](images/direct.png)

## First layout

1. Start with an open, welded mesh roof or an Editable Poly. Choose a surface visible from above. For a closed solid, select just the roof faces and leave the selection available below the modifier.
2. Apply **Tecton Pattern** to the mesh and choose XY. For vertical work choose YZ or ZX. In **Placement**, enable **Selected Faces Only** when working on part of the object.
3. Direct input automatically uses the underlying mesh and clips to its edges. The external target picker stays hidden. The modifier outputs the generated panels alone. Keep a separate copy of the input if the substrate should also render.
4. Open **Mesh Fitting** and choose **Rigid** for individual boards or **Bend to Surface** for cladding. For the roof above use a 320 mm width, 190 mm depth, 14 mm joint, Bend to Surface and two subdivisions. Turn off normal alignment for vertical thickness.
5. Turn on **Adaptive subdivision**, start at 1 mm error and compare the refined count with a higher tolerance. Turn off **Draft Preview** to see full detail.
6. For joints measured along a slope, try **Preserve surface joints**. Check the fold lines. Switch it off for surfaces that cannot unfold without stretching.

## What gets cut

Direct layouts intersect the panel footprint with the selected mesh perimeter, including holes and separate islands. In the external workflow enable **Clip to target edges** to intersect the same perimeter with the spline and any openings. The cut is computed in the layout plane after layer transforms. Target edges keep their projected coordinates. Pattern dimensions and spline outlines still use the 0.1 mm layout grid.

The cut is exact in that plane within numerical tolerance. Rigid panels can overhang after rotation. Height, normal offsets and deformation can move the finished rim. Captured custom mesh elements remain whole and are omitted when their bounds cross an edge. Narrow scraps still obey the minimum cut setting. Clearance controls apply to the underlying layout boundary, not each target edge.

For directional layouts, choose a single sheet without overlapping projections. A closed box with top and bottom selected is unsuitable. Weld coincident vertices, avoid nonmanifold edges and separate faces that meet only at a point. Edge-on triangles are skipped. The target allows 500,000 vertices and 250,000 triangles, up to 32,768 exposed edges and 2,048 perimeter segments after straight runs are merged. Dense masks may hit the work budget first.

## Physical joint spacing

**Preserve surface joints** unfolds connected triangles across shared edges using their measured lengths. For example, a 2 mm gap across a roof crest with 3:4 slopes projects to 1.6 mm from above. The setting preserves the 2 mm distance measured on the developed surface. It applies to direct input only. Start with a slope or a folded strip and use the panel origin and angle to position the joints.

The first eligible triangle in each component establishes the orientation. A vertical first triangle is supported in unfolded mode. Its horizontal tangent sets U and the face winding determines the sheet normal. Check the direction of thickness before applying offsets. The layout uses unfolded coordinates, including the coordinates for pattern origins, openings and local layers. The face frames supply orientation and thickness. Reach and interpolated target normals are intended for directional projection. A rigid panel spanning a crease uses one frame and can bridge the fold. Use Bend to Surface to cut the panel at the fold. No mode guarantees a fixed gap between raised outer edges.

### Continue a pattern around a fold

Start with a welded mesh. Choose **Preserve surface joints** and **Bend to Surface**. Try zero subdivisions first. A panel crossing a shared fold now gets vertices where its edges meet the crease in the unfolded sheet. Both skins and the rim follow the fold. Each new UV corner interpolates within its original face, so separate texture charts stay separate. Child triangles inherit the material ID.

For example, a 125 mm sheet can fold at 37.5 mm without a joint or a midpoint sample there. On the tested roof, the 5 mm skin reaches 28.75 mm at a 22.5 mm ridge. The two slopes each measure 5 mm to that raised edge. Extra subdivisions still control the rest of the panel. The refined counter includes only panels that received regular subdivision. Crease cuts alone do not increase it.

Crease cuts stop at the endpoints of the shared edge. A fold on one tab of a sheet leaves the flat tab across a gap alone. When a fold ends inside a triangle, the new endpoint also connects to surrounding vertices for triangulation. Those extra edges are hidden.

Two planes share a miter. At three to twelve distinct face directions, the solver fits a common offset in the least-squares sense, once per direction. This is exact when all planes agree and the system has full rank. At an incompatible junction the skin can depart from the requested thickness. A singular system, more than twelve directions or a displacement above four times the requested offset falls back to the winning source face. Use [Check 3D Overlaps](inspection.md#check-finished-panels) to flag crossing faces before committing to a sharp corner.

### Check thickness at folds

With **Preserve surface joints** and **Bend to Surface** enabled, evaluate the modifier and read the projection rollout. The fold count includes vertices on both skins and the rim. A fallback means the corner solver used the source face because it could not compute a stable common offset. The maximum error is the largest absolute difference between the requested offset and the achieved distance along a sampled plane normal.

Turn on **Show projection guides** to mark individual fallback vertices and errors above 0.001 mm with amber crosses. The display records up to 512 problem vertices. It shares the overlay limit with the other guides.

A nonzero error can occur without a fallback at an incompatible multi-plane corner. Reduce the thickness, move a joint onto the crease or split a sharp junction into separate selections. If several vertices occupy the same position, each contributes a sample. The count excludes adaptive trial points. With more than twelve distinct incident directions the fit falls back and the error covers the retained directions only.

### Find overlapping faces

When unfolded triangles cover the same area the modifier stops before caching that chart. The projection rollout shows a pair of one-based source triangle numbers. In MAXScript read `chartOverlapFaceA` and `chartOverlapFaceB` after evaluation. Zero means no pair was reported. For polygons, these numbers refer to the triangulated input at the modifier. Neighboring triangles may share edges and vertices. Check the selected faces or separate the overlapping parts. This test covers overlap in the developed sheet. It cannot detect every 3D intersection between finished panels.

Double curvature, inconsistent cycles and overlapping unfolded islands can invalidate the layout. Split the selection into simpler patches or switch off joint preservation. Changing topology or face order can change the unfolded origin. The editor previews use source bounds. Check the final result in the viewport.

## Refinement and diagnostics

**Subdivisions** sets a hard maximum from 0 to 3. Adaptive mode compares the sampled position at each triangle edge midpoint with the midpoint of the two mapped endpoints. If the deviation exceeds **Error (mm)** the whole panel refines one level. A common level within each panel keeps adjoining triangles connected. Each level multiplies the triangle count by four. Subdivision stops at the maximum even if the requested tolerance is unmet. A narrow feature between samples can still disappear.

**Show projection guides** draws crosses and, where applicable, lines from the source plane to the target. Green means placed, red means a missing sample, amber means beyond reach and magenta means multiple depths. Marks are capped at 2,048 panels. The shared viewport overlay has a line limit. The diagnostic counters in the rollout refer to the full evaluation. Completely clipped candidates have no remaining panel to sample. Guide geometry is transient and excluded from render meshes.

The cache reuses target acceleration data and the perimeter when an edit leaves the target unchanged. Moving the target relative to the layout, changing eligible faces or changing placement settings that affect the prepared data can require a rebuild. A cache hit still generates the panels. Closing and reopening the scene starts with an empty cache.

## MAXScript

Select an open mesh before running this example in a disposable scene.

~~~maxscript
(
    local owner = $
    local panels = TectonPattern widthMM:320 depthMM:190 thicknessMM:25 gapMM:14
    panels.conformMode = 1
    panels.adaptiveProjection = true
    panels.projectionSteps = 2
    panels.projectionToleranceMM = 1
    panels.projectionGuides = true
    addModifier owner panels
    local bounds = owner.max
    format "Placed %, refined %, cache hit %\n" panels.projectionPlaced panels.projectionRefined panels.projectionCacheHit
)
~~~

| Additional property | Default | Effect |
| --- | --- | --- |
| clipTargetBoundary | false | Enable perimeter clipping on a separate target. Always active for direct input. |
| adaptiveProjection | false | Test midpoint error before each level in Bend to Surface mode. |
| projectionToleranceMM | 1 | Error threshold from 0.001 to 10,000 mm. |
| preserveSurfaceJoints | false | Unfold a direct input before placement. |
| cornerSamples | Read-only | Final placed vertices with at least two incident plane directions. |
| cornerFallbacks | Read-only | Fold vertices using the source face instead of a fitted offset. |
| maxCornerErrorMM | Read-only | Worst absolute plane offset error in millimeters. |
| projectionGuides | false | Request viewport diagnostics. |
| projectionRefined | Read-only | Number of placed panels subdivided at least once. |
| projectionCacheHit | Read-only | 1 for a reused target, 0 otherwise. |

Use ./scripts/test-max2027.ps1 -Test direct for the automated render and reload. See [ADR 021](decisions/021-direct.md) and the [projection settings](conformance.md).
