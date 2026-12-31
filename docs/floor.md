# Panel patterns in Tecton Floor v10

## Use it in 3ds Max 2027

Build both modules and run [the session loader](../scripts/load-max2027.ms) as described in [Max development](max2027.md). The loader can add the floor module to a process where the previous grid is already registered. Restart Max to replace an already loaded module. Load both modules before opening a saved test scene.

1. Draw a closed, flat spline with straight segments in one local plane. An opening must be another closed spline in that same shape. Keep all knots at the same local Z for XY. For a vertical spline select YZ (constant X) or ZX (constant Y).
2. Select the shape and apply **Tecton Floor** from the modifier list. To use the Listener on the selected shape, run the line below after loading.

~~~maxscript
addModifier $ (TectonFloor widthMM:500 depthMM:250 thicknessMM:40 gapMM:10 patternID:9 patternAngle:17.25 patternSeed:73 densityPercent:85 heightVariationPercent:30 originUMM:-75 originVMM:45 minimumCutMM:50)
~~~

3. Edit the shape below the modifier to change the footprint. Open **Panel Pattern → Browse patterns…**. Search by name and choose a thumbnail with **Use pattern** or a double click. Cancel leaves the selection intact. The samples use a fixed window and full density. The Random sample uses the current seed. The viewport shows the actual clipping, density and heights. Select **About TECTON KIT** in the chooser for author and license details.

| Thumbnail | patternID | Row placement |
| --- | ---: | --- |
| Aligned | 0 | Joints line up across rows |
| Half bond | 1 | Alternate rows shift left by half the pitch |
| Third bond | 2 | Three rows cycle through zero, one third and two thirds of a pitch |
| Random | 3 | Each row gets a repeatable left shift from zero up to one pitch |
| Quarter | 4 | Advance by one quarter of the pitch for four rows |
| Zigzag | 5 | Joints step left by thirds and back over four rows. Panels remain axis aligned |
| Checker | 6 | Leave alternate cells empty and reverse on each row |
| Basket | 7 | Alternate horizontal and vertical pairs. Depth sets strip width. Length is twice Depth plus Gap. Width is ignored |
| Diagonal | 8 | Aligned boards with a built-in 45° turn |
| Herringbone | 9 | Interlocking rectangular boards with square ends. Use Width ≥ Depth |
| Chevron | 10 | Alternating 45° parallelograms with vertical end cuts. Width sets horizontal run and Depth is perpendicular strip thickness |
| Hexagon | 11 | Regular point-up hexagons. Width sets the distance across parallel faces. Depth is ignored |
| Fifth bond | 12 | Shift left by one fifth of the pitch each row |
| Paired rows | 13 | Two aligned rows, then two half-shifted rows |
| Wave bond | 14 | Course shifts in fifths of a pitch follow 0, 1, 3, 4, 3, 1 |
| Triple weave | 15 | Three strips per square, alternating orientation. Depth sets strip width |
| Quad weave | 16 | Four strips per square. As for Triple weave, Width is ignored |
| Diamond | 17 | Staggered rhombi with Width and Depth as diagonals and a perpendicular gap |
| Triangles | 18 | Split rectangular cells into two triangles, leaving a perpendicular gap along the diagonal |
| Cross split | 19 | Alternate split direction on adjacent cells |
| [Custom motif](motifs.md) | 20 | Use **Motif designer** to build a cell or load a preset. The gallery holds the twenty built-in patterns. |

Angle rotates the lattice counterclockwise in the selected plane about the lower bounding-box corner. U/V offsets move along the rotated axes. The boundary and influence sources stay fixed. Columns advance along U and rows along V. Earlier rows and columns can still intersect the boundary. Pitch includes the gap. For the original bonds, row shifts round down to a 0.1 mm tick. Thickness extends along the positive remaining axis.

**Distribution → Edit layers** opens the [layer editor](distribution-design.md). Three base controls apply before the stack. Density is a probability per candidate, so a small room may differ from the requested percentage. Increasing it restores panels without moving the ones already present. Height variation reduces thickness independently from panel to panel, down to at least 0.1 mm. It never changes the base. Change the seed for a different realization of all enabled variations. With full density, constant height and a regular bond, changing the seed has no visible effect.

| Control | Default | Range in the Max adapter |
| --- | ---: | --- |
| widthMM | 600 | 1–10,000 mm |
| depthMM | 300 | 1–10,000 mm |
| thicknessMM | 20 | 1–10,000 mm |
| gapMM | 3 | 0.1–1,000 mm |
| patternID | -1 | -1 follows stagger, 0–19 select a built-in pattern, 20 selects the embedded motif |
| motifData | empty | Versioned [motif JSON](motifs.md) with its own cell spacing and element dimensions |
| patternAngle | 0 | −360,000° to 360,000°, animatable |
| stagger | false | Legacy script flag, ignored after choosing a thumbnail until patternID returns to -1 |
| patternSeed | 0 | 0–1,000,000 |
| densityPercent | 100 | 0–100, animatable |
| heightVariationPercent | 0 | 0–100, animatable |
| originUMM, originVMM | 0 | -100,000 to 100,000 mm relative to shape minimum |
| minimumCutMM | 0 | 0 to 10,000 mm |
| patternPlane | 0 | 0 XY, 1 YZ, 2 ZX |

Lengths are local physical millimetres. Positive gaps separate tiles. Zero minimum keeps all pieces. A positive minimum removes each connected piece whose span along the first panel edge or its perpendicular is smaller than the threshold. Equality survives. A narrow arm attached to a larger piece may remain. Removed cuts leave open space. Adjust the origin to balance border cuts without removing them. Half bond repeats every two row pitches along V before distribution. Rotate the node to orient a local plane freely in world space. Curved targets and direct fitting to arbitrary mesh faces are outside this version. Faces use hard shading. Generated panels default to MAXScript material ID 1 without a generated UV layout. [Captured mesh variants](motifs.md#mesh-variants-and-materials) retain their material IDs and channel‑1 UVW coordinates. Assign a matching material to the target node.

## Repeat and clipping

Open **Panel Pattern → Repeat and clipping**. Select a cycle length from 1 to 16. Zero switches off the offsets and skips while leaving clipping available. Choose rows, columns, their sum or their difference. Phase shifts the starting step. The first step is numbered zero and negative addresses wrap around the same cycle.

U and V move along the rotated pattern axes. N lifts or lowers the entire panel along the local surface normal. For each axis the offset equals the step number times the per-step increment plus that step’s adjustment. **Skip** removes the step. The live preview shows a sample of the lattice before layers and clipping. Lighter panels sit higher. OK commits the draft together, Cancel discards it and Reset restores the defaults.

For example, set **Aligned**, Width 590 mm and Gap 10 mm. With a three-row cycle and increments of −200, 0 and 12 mm, joints step left by a third of a pitch and the bases rise by 0, 12 and 24 mm. Enter −12 mm in the last N adjustment to level the last two rows. A two-column cycle with a V increment equal to half the depth plus half the gap creates a vertical running bond.

| MAXScript property | Default | Meaning |
| --- | --- | --- |
| repeatCount | 0 | Off or 1–16 steps |
| repeatAxis | 0 | 0 row, 1 column, 2 row + column, 3 row − column |
| repeatPhase | 0 | Signed phase in steps, ±1,000,000 |
| repeatStepMM | [0,0,0] | U/V/N increment per step |
| repeatExtraMM | Zero vectors | Per-step U/V/N corrections |
| repeatOmit | Zeros | 1 skips that step |
| clipAfter | false | Clip after applying layer transforms |

The tabs use one-based MAXScript indexing. Index 1 controls step zero. The controls are static. A repeat works on the signed placement keys of a preset. For weave, herringbone and split cells the column includes the individual strip or piece. This preserves independent seeded choices. Moving a panel into a different region can change its sampled field.

~~~maxscript
(
    local pat = $.modifiers[1]
    pat.patternID = 0
    pat.widthMM = 590
    pat.gapMM = 10
    pat.repeatCount = 3
    pat.repeatAxis = 0
    pat.repeatStepMM = [-200,0,12]
    pat.repeatExtraMM[3] = [0,0,-12]
    pat.clipAfter = true
)
~~~

By default the repeat is placed first, the panel is cut and then layers move the solid. **Clip after layer transforms** instead cuts the posed solid against the outline and openings along the surface normal. The search includes panels that can move into the boundary. Minimum cut then uses the projected span of each final piece along the first projected edge and its perpendicular. If that edge projects to a point, the next edge sets the direction.

Large offsets, scaling or tilt can increase the candidate count and cut work. Reduce their reach or enlarge the panel pitch if a limit is reached. Offsets and their combined value must stay within ±100,000 mm per axis. The editor does not resolve panel-to-panel collisions. For split triangles the diagonal gap must be small enough to leave two nonempty pieces.

## Legacy influence fields

Expand **Legacy influences** and pick sources there or set these MAXScript properties. The X button clears a reference. The three inputs can be combined.

| Source | What is sampled | Controls |
| --- | --- | --- |
| objectSource | Projected pivot of a helper or another node | objectRadiusMM, objectDensity, objectHeight |
| splineSource | Nearest point on a separate open or closed guide spline | splineRadiusMM, splineDensity, splineHeight |
| imageSource | Standard Bitmap texture, fitted to the local outline bounds | imageDensity, imageHeight |

Every source starts at +100 density and 0 height. Each signed strength ranges from −100 to 100. At +100, panels near a source or over white pixels retain full strength and those beyond the radius or over black pixels receive zero. Negative values invert the ramp. Zero disables the channel. At +50 the weakest areas retain half strength. Source factors multiply independently for density and height. A zero height factor keeps a 0.1 mm panel. Use density to remove panels. Factors apply before seeded variation.

Both radii default to 500 mm and range from 0.1 to 1,000,000 mm. Distance falls off linearly in the local working plane. Moving the source perpendicular to the plane has no effect. The object input measures distance to the pivot rather than the mesh surface. Curved guide segments are approximated by 16 straight chords each. Guide curves are allowed even though the floor boundary still requires straight edges. Keep the input independent of the target to avoid cycles.

For example, to keep all panels and taper their thickness near the edges of a path, select the floor with Tecton Floor on top and use an existing spline called Guide.

~~~maxscript
(
    local pat = $.modifiers[1]
    pat.splineDensity = 0
    pat.splineHeight = 100
    pat.splineRadiusMM = 800
    pat.splineSource = getNodeByName "Guide"
)
~~~

For an image, set imageSource to a standard bitmapTexture with a readable file up to 4096 × 4096. Keep that file available when sharing the scene. The adapter uses Max linear RGB luminance and ignores alpha, UV transforms and procedural maps. The top edge maps to maximum V. Bilinear sampling uses nominal panel centers and clamps at the boundary. The entire clipped panel shares one sample, including disconnected pieces. Missing node references are neutral. Avoid instancing one modifier stack across differently transformed targets with spatial fields. See [ADR 008](decisions/008-influences.md).

## If the shape passes through unchanged

- Check for open, curved or nonplanar segments. Max must provide a Bezier representation. The adapter checks effective linearity and allows up to 0.01 mm normal deviation from the first knot.
- Use one outer ring and disjoint holes wholly inside it. Winding and ring order do not matter. No touching, crossing, nested islands, overlapping segments or duplicated closing knots. Keep at most 128 total knots and local coordinates within ±100,000 mm.
- Coordinates and dimensions round to 0.1 mm before clipping. Tiny features can disappear or become invalid. Distinct vertices that would collapse in the host conversion are rejected. A layout that misses the entire footprint produces no floor.
- Increase the tile size if the layout exceeds the work or memory limits below. A failed evaluation preserves the source shape. Check the status below **Motif designer** for corrective guidance or the removed piece count. After evaluation, read `$.modifiers[1].lastEvaluation` in MAXScript. A nonnegative value counts removed pieces. Negative values indicate waiting (-1), source or plane (-2), dimensions (-3), invalid loops (-4), legacy axis diagnostic (-5), resource limit (-6), empty result (-7), conversion (-8), internal failure (-9), out-of-bounds input (-10), invalid spatial source (-11), unsupported bitmap (-12), herringbone dimensions (-13), invalid layer settings and sources (-14), invalid repeat settings (-15) or an invalid motif (-16). Instances share the most recent evaluation. The count excludes candidates omitted by density. If every piece is removed, including at zero density, Max shows the source shape.

## Standalone contract

[planar::decompose](../include/tectonkit/core/planar.hpp) accepts a Boundary of implicitly closed rings in mm. It returns an integer cell grid or planar::Error. The overlap helper takes a sorted axis and returns a half-open range of intersecting cells. [generate_floor](../include/tectonkit/generators/floor.hpp) returns a Floor, planar::Error or FloorError. The standalone dimensions each accept 0.1–10,000 mm. Floor contains an owned indexed Mesh, a visibility mask per triangle and an occupied tile count. A tile split by a cutout counts once even if it has several components.

For unrotated IDs 0–7 on orthogonal boundaries without active layers or repeats, each pass permits 65,536 candidates and 250,000 tile-cell intersections including empty cells. Both passes classify cuts identically. The first counts retained cells. The default 64 MiB payload budget reserves at most eight vertices, twelve triangles and twelve edge masks per occupied cell, excluding temporary storage and Max's mesh copy. See [ADR 005](decisions/005-floor.md).

Active repeats, layers, rotated and polygonal cases use the [polygon path](decisions/009-polygon.md). [ADR 011](decisions/011-repeat.md) describes the transformed clipping path. The straight-edge boundary may be concave, with disjoint interior holes. Triangles are supported. Input vertices snap to 0.1 mm. Intersections use double precision. Very thin features can be lost or rejected in float conversion.

## Verification

### Desktop checklist for a future authorized session

Run [preview-floor.ms](../scripts/preview-floor.ms) in a fresh empty Max session after building. The fixture creates a 3,200 × 2,100 mm L-shaped room with two openings. V1 desktop testing verified the editable openings and gap changes. V5 desktop testing is pending.

1. Verify the repeat preview, reset, cancel, one-step undo and clip order. Check all twenty thumbnail labels and the selected highlight. Choose Third bond, undo and redo. Compare joint placement to the schematic.
2. Set Random, density 65, height variation 75 and seed 73. Inspect heights in perspective. Change seed and restore 73.
3. Set density to zero and check the recovery message. Restore 100. Move the left opening with Show End Result enabled. Check that unaffected panels retain their heights.
4. Check layout at different display scales, including scrolling to the status text. Verify the three rollouts and the object, spline, bitmap and clear controls.

### Automated checks

Run the CPU presets and then `./scripts/test-max2027.ps1 -Test floor`. The Batch fixture builds a 3,000 × 2,100 mm footprint, removes a 1,100 × 900 mm corner and a 500 × 500 mm opening. A single oversized tile must give 5,060,000 mm² of top area. The test switches to smaller staggered panels, saves and reopens the scene, checks that it remains editable and renders floor.png. The test also verifies six physical scales, threshold equality, empty-result recovery and YZ and ZX dimensions. A second Batch process loads pattern.max and distributed.max and edits the saved controls. The distribution fixture checks undo, zero-density recovery, varied heights, a seed change, vertex-for-vertex replay and Scanline rendering. Pass `-PreviousPattern` with the v2 pattern.max fixture to verify its 864 faces. Optionally pass `-LegacyFloor` with a trusted floor.max from the original v1 test to verify the original 928 faces and zero defaults. The runner prints a unique directory under out/max-tests containing the scene, image and logs.


Run `./scripts/test-max2027.ps1 -Test influence` for the projected pivot, spline, exact black/white PNG, combined height, invalid source recovery and fresh-process reference checks. Keep gradient.png next to the generated fields.max. Run `./scripts/test-max2027.ps1 -Test gallery` to create gallery.max and gallery.png. It compares all twenty meshes and checks foreground samples in each rendered region. The floor test also accepts `-PreviousDistribution` with the trusted v3 distributed.max fixture (516 faces).


Run `./scripts/test-max2027.ps1 -Test polygon` for a 5.67 m² outline with a sloped notch and triangular hole, 80 angle and pattern combinations, undo, Scanline rendering and fresh-process reopening. Optionally pass `-PreviousGallery` with the v4 gallery.max for a zero-angle compatibility check.

Run `./scripts/test-max2027.ps1 -Test layers` for stack defaults, references, animated camera depth, Scanline coverage, order, chance, mute, solo, world transforms, undo/redo, cloning and fresh-process reload. Pass `-PreviousFields` with a trusted v5 fields.max and keep its bitmap available to verify the previous 2.5 mm result. The offscreen test drives the editor separately. Verify the actual Max button, undo of a modal edit, node selection and file dialog during a future authorized desktop session.

Run `./scripts/test-max2027.ps1 -Test repeat` in PowerShell to exercise offsets, skipping, invalid-input recovery, undo, all twenty transformed patterns with a hole, a Scanline render and a fresh-process reload. Pass `-PreviousLayers` with a trusted v6 layers.max to check migration. Keep the referenced bitmap available.

Run `./scripts/test-max2027.ps1 -Test motif` to exercise the original two [example presets](../presets), seed variation, invalid data, undo, clone, repeat, render and fresh-process reload. Pass `-PreviousRepeat` with a trusted v7 repeat.max to check its 2,660 faces.

Run `./scripts/test-max2027.ps1 -Test variants` to capture a Max box and edited mesh, delete the source, verify the rebuilt UV and material ID, then generate the mosaic example. The fixture checks weights, UV seams, both rendered colors and a fresh-process reload. Pass `-PreviousMotif` with a trusted v8 motif.max to verify legacy data.

Run `./scripts/test-max2027.ps1 -Test surface` to check physical projection, independent channels, seeded material choices, undo, clone, invalid input, Scanline rendering, reload and captured overrides. Supply `-PreviousVariants` with a trusted v9 variants.max to check migration. The floor fixture also verifies texture scale across six system-unit settings.
