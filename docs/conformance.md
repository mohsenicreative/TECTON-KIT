# Project panels onto a mesh

[Visual guide](README.md) · [Direct mesh layouts](direct.md) · [Layout diagnostics](inspection.md)

For a mesh without a separate spline, see [Direct mesh layouts](direct.md). This page describes using an external target.

Use **Mesh Fitting** for a roof, a sloping floor or a relief surface. The spline defines the pattern footprint. A separate scene object supplies the surface and optional face selection.

![Automated Scanline render of panels projected onto both slopes of a roof](images/conformance.png)

## First layout

1. Draw a closed, straight-sided rectangle in XY below a mesh roof. In Top view check that they overlap. Apply **Tecton Pattern** to the rectangle.
2. Choose **Placement → Project onto Mesh**, then **Pick Target Mesh** and click the roof. Open **Mesh Fitting**. The target must convert to triangles and cannot depend on this modifier.
3. Set **Reach (mm)** larger than the distance from the rectangle to the ridge. Both directions along local Z are searched. A YZ layout searches along X and a ZX layout along Y.
4. Use **Rigid** for individual boards. Switch to **Bend to Surface** for materials that follow changes in slope. Start with one subdivision. Check the gaps around the ridge.
5. For only one roof slope, select the desired faces on the target and enable **Selected Faces Only**. The evaluated triangle mesh must carry the selection. An empty selection produces no eligible surface. The target remains in the scene.
6. Adjust **Offset (mm)** to lift the panels clear of the surface. Disable projection to return to the flat layout. **Clear** removes the reference.

## Choosing a placement

**Rigid** samples the center of the bounds of each generated panel in the layout plane. Its dimensions and shape stay fixed. Its corners can extend beyond the selected area or intersect the surface. A panel cut by an opening still has one placement frame.

**Bend to Surface** requires a hit at the center and every sampled vertex. It projects the base and applies each vertex’s existing height plus offset along its sampled normal. A missing sample removes that whole panel. Increasing **Subdivisions** from 0 to 1, 2 or 3 multiplies the triangle count by 4, 16 or 64. Use **Draft Preview** for zero additional subdivisions while editing. The different sampling density can affect coverage.

**Align to normals** orients a rigid panel or the height direction of a deformed panel. Turn it off to retain the layout normal. **Smooth normals** blends area-weighted normals from eligible triangles sharing vertex indices. Turn it off for hard facets. Face winding is normalized toward the positive layout axis. Target smoothing groups, custom normals, materials and UVs are not sampled. The generated panels keep their own UVs and material IDs.

## Reading the rollout

| Counter | Meaning and action |
| --- | --- |
| Faces | Eligible target triangles after selection and projection checks. |
| Edge-on ignored | Degenerate or nearly vertical faces relative to the projection plane. Try a different layout plane. |
| Placed | Panels with all required samples. |
| Missed | A required sample found no eligible triangle. Check the footprint and face selection. |
| Beyond reach | A hit exceeded the maximum absolute distance from the layout plane. Increase Reach. |
| Multiple hits | At least one query saw distinct depths. The nearest surface wins, with the original triangle order breaking equal-distance ties. Select one layer to isolate it. |

A failed panel counts against the first failed sample. Multiple hits can overlap other counts. Status −21 indicates an unusable target or incompatible settings, including Follow Path. Status −22 indicates that no panel passed the projection tests. If the target is deleted, disable projection or pick another mesh. Failure leaves the source spline in the stack.

## MAXScript

The example assumes a target named TK_Target and a rectangle named TK_Conform with no existing modifier. Force evaluation before reading diagnostics.

~~~maxscript
(
    local board = getNodeByName "TK_Conform"
    local panels = TectonPattern widthMM:240 depthMM:190 thicknessMM:25 gapMM:14
    panels.conformTarget = getNodeByName "TK_Target"
    panels.conformMesh = true
    panels.conformMode = 1
    panels.projectionReachMM = 1500
    panels.projectionOffsetMM = 8
    addModifier board panels
    local bounds = board.max
    format "Placed %, missed %, beyond reach %\n" panels.projectionPlaced panels.projectionMissed panels.projectionDistant
)
~~~

| Property | Default | Values |
| --- | --- | --- |
| conformMesh, selectedFacesOnly | false | Enable projection and optionally filter target faces |
| conformTarget | undefined | Separate node convertible to a triangle mesh |
| conformMode | 0 | 0 rigid, 1 deform |
| alignToNormals, smoothTargetNormals | true | Orient panels and interpolate target normals |
| projectionReachMM | 1000 | 0.1–100,000 mm |
| projectionOffsetMM | 0 | −100,000 to 100,000 mm |
| projectionSteps | 1 | 0–3 in Bend to Surface |

When a target edge coincides with the spline, switching system units can introduce a tiny gap in the converted coordinates. The Max adapter aligns external target X and Y values to the local 0.1 mm grid only within one relative float epsilon, capped at 0.00001 mm. It leaves depth and direct mesh inputs unchanged. The output check still rejects triangles that collapse at Max precision.

For adaptive subdivision, boundary clipping, diagnostics and cache behavior see the [direct mesh guide](direct.md).

Read-only counts are projectionFaces, projectionIgnored, projectionPlaced, projectionMissed, projectionDistant and projectionMultiple. They describe the latest evaluation.

## Limits and verification

This is directional projection. The original joints, openings and distribution layers are computed in the flat layout before projection. Spacing measured along a slope may change. Sampling can bridge narrow holes and jump between overlapping surfaces. Turn on **Clip to target edges** for [exact trimming in the projection plane](direct.md) on a single sheet. Directional projection cannot wrap around overhangs or guarantee collision clearance. Dense subdivision can exceed the work or memory limits. The target is limited to 500,000 vertices and 250,000 triangles before filtering.

Run ./scripts/test-max2027.ps1 -Test conform for the roof render and fresh-process reload. See [ADR 020](decisions/020-conformance.md) for the geometry and host contracts.

In Progressive mode, disable projection guides and set Preview Layer to zero to allow background refinement. The first sample and scene capture run on the host. A worker can project the full layout onto copied triangles and share the prepared index if the input still matches. Check `projectionCacheHit` after refinement. Editing the target or selected faces invalidates the result. See [performance controls](performance.md).
