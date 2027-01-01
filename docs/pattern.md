# Tecton Pattern v43

[Visual guide](README.md) · [Pattern reference](#pattern-reference) · [Repeat and clipping](#repeat-and-clipping) · [Troubleshooting](#if-the-shape-passes-through-unchanged)

Use **Tecton Pattern** on a closed outline to lay out floors, walls and ceilings. For other inputs, see [spline paths](paths.md), [mesh faces](direct.md) or [projection onto a separate mesh](conformance.md).

## Use it in 3ds Max 2027

[Build and load the plug-ins](max2027.md#launch-with-a-workspace-build) before opening your scene.

1. Draw a closed, flat spline with straight segments. For a hole, add a second closed loop to the same shape. For doors, windows or linked profiles, use [architectural openings](openings.md).
2. Apply **Tecton Pattern** from the modifier list. Choose **Placement → Fill Outline** and the local plane that contains the outline. XY keeps Z constant, YZ keeps X constant and ZX keeps Y constant.
3. Open **Pattern & Size → Built-in Patterns**. Search by name and double-click a thumbnail or choose **Apply Pattern**. Cancel leaves the selection intact.
4. Edit the shape below the modifier to change the footprint. For a large scene, try [progressive previews](performance.md#viewport-detail).

<details>
<summary><strong>MAXScript example for a selected outline</strong></summary>

~~~maxscript
addModifier $ (TectonPattern widthMM:500 depthMM:250 thicknessMM:40 gapMM:10 patternID:9 patternAngle:17.25 patternSeed:73 densityPercent:85 heightVariationPercent:30 originUMM:-75 originVMM:45 minimumCutMM:50)
~~~

</details>

## Command panel

Placement and Pattern & Size open first. In Placement, the highlighted card shows the active mode. The gold lines represent the outline, route or projection direction. A mesh shows an automatic coverage illustration in place of the spline choices. Expand the other rollouts as needed.

| Rollout | What to do |
| --- | --- |
| Placement | Choose **Fill Outline**, **Follow Path** or **Project onto Mesh** on a spline. **Cover Mesh Faces** appears automatically on a mesh. |
| Pattern & Size | Pick a built-in layout or open Pattern Editor for saved patterns and custom meshes. On a path, Height is one course and Wall Height spans the whole path surface. |
| Layout & Joints | Open Layout Studio or set Joint, origin, Min Piece and Repeat & Clipping. |
| Distribution & Influences | Set density, height variation and seed. Choose a Preview Layer from 1 to 16 or enter 0 to turn it off. |
| Mesh Fitting | Choose rigid or bent panels, normal alignment, reach, subdivision and projection guides. |
| Openings & Cutouts | Add doors, windows or spline profiles and set clearances. |
| Edges & Shading | Tune edge profiles, smoothing and normals. |
| UVs & Materials | Choose physical scale, texture channels and weighted material IDs. |
| Diagnostics | Inspect overlap and self-intersection counts. Cleanup removes pieces and runs synchronously. |
| Viewport & Performance | Set preview quality, CPU threads and cache budgets. Save first before using Maximum Performance. |
| Output | Bake Instances adds full-detail nodes while keeping the procedural original. |

Switching spline placement changes both mode flags in one undo step. Returning to a mode keeps its settings. A mesh uses the faces below the modifier, even if the modifier previously followed a path.

## Browse built-in patterns

![Built-in Patterns in 3ds Max with Herringbone selected and a 95 × 38 mm sample](images/browser.png)

1. Start in **Pattern & Size → Built-in Patterns**. Choose **Rows & bonds**, **Weaves**, **Angled** or **Geometric**. Search narrows the chosen family. The counter tracks visible patterns.
2. Check **Compact** to fit more cards. If the selection disappears, the first match becomes active. Clear the search and return to **All families** to see every pattern.
3. Select a card to see a larger sample. Try **Zoom in** for a closer look at the joints. The hints explain which dimensions drive the layout. Change the dimensions in Max and reopen the browser to refresh the sample.
4. Double-click a card or choose **Apply Pattern**. Undo restores the previous pattern. **Cancel** leaves it unchanged. Use **Pattern Editor → Saved Patterns** for custom designs.

The thumbnails use consistent example proportions. The detail sample uses the panel dimensions, joint, pattern angle and seed captured when the browser opened. It shows a flat base layout at full density. Check the viewport for the actual boundary, openings, origin, repeat adjustments, path or mesh placement and influence layers. The colors separate neighboring panels and have no effect on material IDs.

A sample that would draw more than 2,048 candidates stops early. Zoom in or adjust the dimensions. For Herringbone, width must equal or exceed depth or course height. The browser can still select a pattern so you can correct its dimensions on the rollout.

## Pattern reference

![Twenty built-in Tecton Pattern layouts rendered in 3ds Max](images/patterns.png)

Choose **About TECTON KIT** in the gallery for author and license details.

| Pattern | `patternID` | Placement |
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
| [Custom motif](motifs.md) | 20 | Use **Pattern Editor** to build a cell or load a preset. The gallery holds the twenty built-in patterns. |

## Layout Studio

Open **Layout & Joints → Layout Studio**. To center a seam around a door, start with **Top view**, drag inside the dial and check the cuts along both jambs. Drag the gold ring to rotate the pattern. Hold **Shift** to snap positions to 10 mm or angles to 15°. Use the fields for exact coordinates. **Reset** sets both offsets and the angle to zero.

![Layout Studio showing the sampled pattern, origin control and rotation ring](images/studio.png)

- The cyan cross wraps every panel width plus one joint in both directions. The fields show the full offsets. This is a movement scale, so one turn through the dial can produce a different layout for staggered or custom repeats.
- **Viewport** overlays sampled cyan edges on the existing mesh while the modifier is active. Turn it off to see just the committed result. **Manual** pauses automatic updates in Layout Studio until you select **Refresh**.
- **Apply Layout** commits changed fields together. One Undo restores the previous values. **Cancel** discards the draft. If the frame, modifier or input changes, reload to discard stale edits and read the current settings.

Viewport wires also work in Built-in Patterns, Pattern Editor, Repeat & Clipping, path, opening and edge previews on evaluated outlines and spline paths. They use the last evaluated input. Small details can be omitted on dense layouts. The browser and canvas sample up to 512 panels without edge finishing. On a mesh, check the **Mesh Projection** label before judging coverage. Influence Layers has its own Apply and reload controls.

### Edit in the viewport

1. Activate a viewport that looks toward the pattern plane. Keep Tecton Pattern active in the modifier stack.
2. In **Layout Studio**, click **Edit in active viewport**. The cyan cross marks the U/V origin. The gold ring shows the rotation control.
3. Drag the cross to translate, or drag the ring to rotate. Hold **Shift** for 10 mm or 15° snapping. Right-click during a drag to restore the values at the start of that drag.
4. Turn off the tool to finish dragging. **Apply Layout** writes the draft to the scene. To change viewports, turn the tool off, activate the other view and turn it on again.

![Gold rotation ring and cyan origin cross over a panel layout in the Top viewport](images/viewport-handles.png)

The layout ring changes size as you zoom. On a mesh it tilts to the nearest eligible triangle beneath the origin, within projection reach. The ring extends along that triangle’s plane across the entire handle. If there is no matching face it returns to the source plane. Offsets and angles stay in the source U/V coordinates. Switch views if you are looking edge-on at the editing plane.

### Reuse a layout

**Save layout…** exports the current draft to a `*.layout.json` file. You can save a variation and then cancel the scene edit. To use one, choose **Load layout…**, review the draft and click **Apply Layout**. A failed load leaves the draft unchanged.

| Travels with the layout | Stays with each modifier |
| --- | --- |
| Pattern or custom motif, repeat steps, omissions, fit and clipping | Outline, path, projection target and openings |
| Width, depth, thickness, joint and minimum cut in mm | Edge finish, material and UV settings |
| U, V, rotation, seed, density and height variation | Influence layers, node references and viewport settings |

The 4 MiB limit includes any embedded motif geometry. For a single tile design without the layout settings, use a [motif preset](motifs.md).

### Edit several objects

Open **Layout Studio** on the reference object. Leave **Active modifier only** selected to work on just that modifier. For a group edit, choose a scope first.

| Scope | Example with starting U values of 0 and 40 mm |
| --- | --- |
| **Match active origin and angle** | Set U to 25 mm. Both layouts use 25 mm in their own coordinates. |
| **Apply relative changes** | Move U by 25 mm. The two layouts end at 25 and 65 mm. |
| **Align coplanar outlines** | Continue a pattern across adjoining outlines. Max compensates for differences in position and in-plane rotation. |

1. With the editor open, select additional objects in Max and click **Capture selection**. Tecton Pattern must be the top modifier. Check the counts. The reference stays included even if you deselect it. Capture again to change the group.
2. Choose what to copy under **Also match**. **Pattern and repeat** includes the motif and clipping. **Size and joints** includes thickness and minimum cut. **Distribution** copies seed, density and height variation. These settings are copied directly even in relative mode. Alignment enables all three.
3. Enable **Viewport**. Cyan wires show the reference and gold wires show the other objects. Check the preview count. Up to 16 objects are sampled, including instances. A missing preview does not remove an object from the edit.
4. **Apply Layout** updates the captured modifiers in one undo step. If a stack or frame changes, reload or recapture before applying.

**Shared modifiers affect all their instances**, including unselected ones. A shared modifier receives each change once. Use separate modifiers for alignment. Alignment requires planar outlines with matching normals, equal uniform in-plane scale and **Fit** off. It aligns the layout grid. Openings, minimum cuts, local influence fields and clipping can still produce different edges. Paths and projected meshes cannot use this mode.

![Layout Studio with three preview objects, two modifiers and a shared influence source](images/selection.png)

### Share influence layers

Choose **Follow active layers** for a captured group and apply. For example, place a distance guide on the reference, then adjust its falloff to affect several walls. Each follower evaluates the source layers in its own placement frame. Editing the source updates followers. Pattern and size changes are one-time copies.

The source needs local layers and a topmost Tecton Pattern modifier. Chained links and dependency cycles are unsupported. **Keep layer links** leaves existing relationships alone. **Restore local layers** disconnects the followers and recovers their previous stacks. You can also detach a single follower in its layer editor.

### Influence handles

Open **Influence Layers** and select a grid, pivot or spline layer. Choose **Surface** or **World** and the projection plane. In 3D mode the ring lies in UV or XY through the anchor. For unwrapped paths, use the world frame or edit the local values numerically.

- **Edit period in viewport** controls one grid period from the frame origin. **Edit reach in viewport** controls radius from a pivot or the first point of a spline. Drag the gold ring. Hold **Shift** to snap to 10 mm. These rings retain physical scale as you zoom.
- For pivot and spline layers, enable **Drag falloff rings instead of radius**. The outer orange ring adjusts the start threshold. The inner blue ring adjusts the end. Drag from the center if the end is 100%. Hold **Shift** for five percentage points. At a 100 mm radius, 25% start and 75% end place the rings 75 mm and 25 mm from the anchor.
- Enable **Viewport** and **Influence Weights** for a sampled wire heatmap. Blue indicates zero weight, green the midpoint and red full weight. Gray marks skipped panels. Crosses identify rejected or blocked samples. The heatmap samples up to 512 panels and 8,192 segments. The spline ring measures a radius from one point. The heatmap shows the effect along the guide.
- Changing the source, frame, projection or layer disarms the handle. Use **Apply** to commit. Camera depth remains numeric.

![Spline influence preview with a 25 to 75 percent falloff](images/falloff.png)

### Projected drafts

Layout Studio, the gallery, the motif canvas and shared geometry previews use the last evaluated target and projection settings. Direct mesh drafts use the target boundary. Projection respects selected faces, normal alignment, reach, offset and deformation. A missing hit or an empty face selection clears the draft wires.

To bound retained memory the editor keeps targets of up to 250,000 vertices and 250,000 triangles. Larger accepted targets show **Source Only** without projected wires. The preview has a separate generation budget and may omit details or stop on a complex layout. Check the applied geometry before rendering.

## Layout controls

Angle rotates the lattice counterclockwise in the selected plane about the lower bounding-box corner. U/V offsets move along the rotated axes. The boundary and influence sources stay fixed. Columns advance along U and rows along V. Earlier rows and columns can still intersect the boundary. Pitch includes the gap. For the original bonds, row shifts round down to a 0.1 mm tick. Thickness extends along the positive remaining axis.

**Distribution & Influences → Influence Layers** opens the [layer editor](distribution-design.md). Three base controls apply before the stack. Density is a probability per candidate, so a small room may differ from the requested percentage. Increasing it restores panels without moving the ones already present. Height variation reduces thickness independently from panel to panel, down to at least 0.1 mm. It never changes the base. Change the seed for a different realization of all enabled variations. With full density, constant height and a regular bond, changing the seed has no visible effect.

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

Lengths are local physical millimetres. Positive gaps separate tiles. Zero minimum keeps all pieces. A positive minimum removes each connected piece whose span along the first panel edge or its perpendicular is smaller than the threshold. Equality survives. A narrow arm attached to a larger piece may remain. Removed cuts leave open space. Adjust the origin to balance border cuts without removing them. Half bond repeats every two row pitches along V before distribution. Rotate the node to orient a local plane freely in world space. Curved targets and direct fitting to arbitrary mesh faces are outside this version. Faces use hard shading. Generated panels default to MAXScript material ID 1 and no mapping. Open [UV and materials](surfaces.md) for physical repeats, transform variation and weighted material IDs. [Captured mesh variants](motifs.md#mesh-variants-and-materials) keep their face IDs and UVW channels 1–4 unless explicitly replaced. Assign a matching material to the target node.

## Project onto a mesh

Choose [Placement → Project onto Mesh](conformance.md) on a flat closed outline. Pick a separate target, then choose Rigid or Bend to Surface under Mesh Fitting. Layout editors work in the source plane. Inspect the projected result in the Max viewport.

## Editing and viewport detail

Leave an editor open to orbit, zoom or pick a source. The draft belongs to the original modifier even if selection changes. Opening another editor brings the existing one forward. Finish or cancel that draft first. Preview geometry uses the last evaluated input at editor launch. Reopen after changing the underlying shape. Standard file dialogs and confirmations can still block interaction.

Use **Viewport & Performance → Draft Preview** for a lighter mesh. It omits edge profiles, generated shading and procedural map and material passes. It uses a minimum path sampling tolerance of 2 mm. Scanline rendering requests full detail. Turn draft off before exporting, taking snapshots, collapsing the stack or editing by face index. These operations can use viewport geometry. Plain flat panels already using sharp edges may show little change. Set Preview Layer to 0 to hide inspection strokes.

## Repeat and clipping

See [spacing and diagnostics](inspection.md) for per-row offsets, independent V joints and whole-grid fitting. These spacing settings also work with the repeat cycle switched off.

Open **Layout & Joints → Repeat & Clipping**. Select a cycle length from 1 to 16. Zero switches off the offsets and skips while leaving clipping available. Choose rows, columns, their sum or their difference. Phase shifts the starting step. The first step is numbered zero and negative addresses wrap around the same cycle.

U and V move along the rotated pattern axes. N lifts or lowers the entire panel along the local surface normal. For each axis the offset equals the step number times the per-step increment plus that step’s adjustment. **Skip** removes the step. Try **Half bond**, **Stair steps** or **Alternate gaps** to populate a new cycle. These replace the cycle and keep your clipping choice. Enable **Adjust individual steps** for overrides. The [live preview](edges.md#draft-previews) includes the layers and cuts. Compare both clipping orders with a Move layer to see the difference. OK commits the draft together, Cancel discards it and Reset restores the defaults.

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

By default the repeat is placed first, the panel is cut and then layers move the solid. **Clip After Transforms** instead cuts the posed solid against the outline and openings along the surface normal. The search includes panels that can move into the boundary. Minimum cut then uses the projected span of each final piece along the first projected edge and its perpendicular. If that edge projects to a point, the next edge sets the direction.

Large offsets, scaling or tilt can increase the candidate count and cut work. Reduce their reach or enlarge the panel pitch if a limit is reached. Offsets and their combined value must stay within ±100,000 mm per axis. The editor does not resolve panel-to-panel collisions. For split triangles the diagonal gap must be small enough to leave two nonempty pieces.

## Edge finishing

Open **Edges & Shading** for the [profile and shading controls](edges.md). All scene and image influences now live in [distribution layers](distribution-design.md). The separate influence parameters were removed without migration. Start with a new scene or a disposable copy.

## If the shape passes through unchanged

- For mesh projection, check the target and eligible faces (−21), then the reach and coverage (−22). Disable projection to see the source layout.
- For path mode, use a single planar spline and check its [turns and thickness](paths.md). In outline mode check for open, curved or nonplanar segments. Max must provide a Bezier representation. The adapter checks effective linearity and allows up to 0.01 mm normal deviation from the first knot.
- In outline mode use one outer ring and disjoint holes wholly inside it. Winding and ring order do not matter. No touching, crossing, nested islands, overlapping segments or duplicated closing knots. Keep at most 128 total knots and local coordinates within ±100,000 mm.
- Coordinates and dimensions round to 0.1 mm before clipping. Tiny features can disappear or become invalid. Distinct vertices that would collapse in the host conversion are rejected. A layout that misses the entire footprint produces no panels.
- Increase the tile size if the layout exceeds the work or memory limits below. If every panel is removed, including at zero density, Max shows the source shape.

### Evaluation status

Check the status below **Pattern Editor** or read `$.modifiers[1].lastEvaluation` in MAXScript. A nonnegative value counts removed pieces, excluding candidates omitted by density. Instances share the most recent evaluation.

| Code | Meaning | Code | Meaning |
| ---: | --- | ---: | --- |
| −1 | Waiting for evaluation | −13 | Herringbone dimensions |
| −2 | Source or plane | −14 | Layer settings or sources |
| −3 | Dimensions | −15 | Repeat settings |
| −4 | Invalid loops | −16 | Motif |
| −5 | Legacy axis diagnostic | −17 | Surface settings |
| −6 | Work or memory limit | −18 | Edge controls |
| −7 | Empty result | −19 | Spline path |
| −8 | Mesh conversion | −20 | Openings or clearances |
| −9 | Internal failure | −21 | Projection target or eligible faces |
| −10 | Out-of-bounds input | −22 | Projection reach or coverage |
| | | −23 | [Paused or cancelled](performance.md#viewport-detail) |

## Standalone contract

[planar::decompose](../include/tectonkit/core/planar.hpp) accepts a Boundary of implicitly closed rings in mm. It returns an integer cell grid or planar::Error. The overlap helper takes a sorted axis and returns a half-open range of intersecting cells. [generate_pattern](../include/tectonkit/generators/pattern.hpp) returns PatternGeometry, planar::Error or PatternError. The standalone dimensions each accept 0.1–10,000 mm. PatternGeometry contains an owned indexed Mesh, a visibility mask per triangle and an occupied tile count. A tile split by a cutout counts once even if it has several components.

For unrotated IDs 0–7 on orthogonal boundaries without active layers, edge settings or repeats, each pass permits 131,072 candidates and 250,000 tile-cell intersections including empty cells. Both passes classify cuts identically. The first counts retained cells. The default 64 MiB payload budget reserves at most eight vertices, twelve triangles and twelve edge masks per occupied cell, excluding temporary storage and Max's mesh copy. See [ADR 005](decisions/005-pattern.md).

Active edge settings, repeats, layers, rotated and polygonal cases use the [polygon path](decisions/009-polygon.md). [ADR 011](decisions/011-repeat.md) describes the transformed clipping path. The straight-edge boundary may be concave, with disjoint interior holes. Triangles are supported. Input vertices snap to 0.1 mm. Intersections use double precision. Very thin features can be lost or rejected in float conversion.

## Verification

### Desktop checklist for a future authorized session

Run [preview-pattern.ms](../scripts/preview-pattern.ms) in a fresh empty Max session after building. The fixture creates a 3,200 × 2,100 mm L-shaped room with two openings. V1 desktop testing verified the editable openings and gap changes. V14 desktop testing is pending.

1. Verify the repeat preview, reset, cancel, one-step undo and clip order. Check all twenty thumbnail labels and the selected highlight. Choose Third bond, undo and redo. Compare joint placement to the schematic.
2. Set Random, density 65, height variation 75 and seed 73. Inspect heights in perspective. Change seed and restore 73.
3. Set density to zero and check the recovery message. Restore 100. Move the left opening with Show End Result enabled. Check that unaffected panels retain their heights.
4. Check layout at different display scales, including scrolling to the status text. Verify the eleven rollouts, edge diagram, profile options and source-specific controls.

### Automated checks

Run ./scripts/test-max2027.ps1 -Test openings to check door thresholds, windows, picked profile geometry, curved faces, draft render parity and saved references.

Run ./scripts/test-max2027.ps1 -Test path to test the [spline workflow](paths.md), render a curved wall and reopen it in a second process. Run ./scripts/test-max2027.ps1 -Test bending to check flat panels, corner joints and mode switching.

Run ./scripts/test-max2027.ps1 -Test inspection to exercise fitted panels, shift undo, guide snapshots and cache invalidation with a moving helper. A fresh process verifies saved controls and recomputed overlap counts.

Run the CPU presets and then `./scripts/test-max2027.ps1 -Test pattern`. The Batch fixture builds a 3,000 × 2,100 mm footprint, removes a 1,100 × 900 mm corner and a 500 × 500 mm opening. A single oversized tile must give 5,060,000 mm² of top area. The test switches to smaller staggered panels, saves and reopens the scene, checks that it remains editable and renders pattern.png. The test also verifies six physical scales, threshold equality, empty-result recovery and YZ and ZX dimensions. A second Batch process loads pattern.max and distributed.max and edits the saved controls. The distribution fixture checks undo, zero-density recovery, varied heights, a seed change, vertex-for-vertex replay and Scanline rendering. The runner prints a unique directory under out/max-tests containing the scene, image and logs.

Run `./scripts/test-max2027.ps1 -Test edges` for rim profiles, mapped triangles, smoothing, Scanline shading and fresh-process reload.

Run `./scripts/test-max2027.ps1 -Test polygon` for a 5.67 m² outline with a sloped notch and triangular hole, 80 angle and pattern combinations, undo, Scanline rendering and fresh-process reopening. Optionally pass `-PreviousGallery` with the v4 gallery.max for a zero-angle compatibility check.

Run `./scripts/test-max2027.ps1 -Test layers` for stack defaults, references, animated camera depth, Scanline coverage, order, chance, mute, solo, world transforms, undo/redo, cloning and fresh-process reload. The offscreen test drives the editor separately. Verify the actual Max button, undo of Apply and OK, node selection and file dialog during a future authorized desktop session.

Run `./scripts/test-max2027.ps1 -Test repeat` in PowerShell to exercise offsets, skipping, invalid-input recovery, undo, all twenty transformed patterns with a hole, a Scanline render and a fresh-process reload. Pass `-PreviousLayers` with a trusted v6 layers.max to check migration. Keep the referenced bitmap available.

Run `./scripts/test-max2027.ps1 -Test motif` to exercise the original two [example presets](../presets), seed variation, invalid data, undo, clone, repeat, render and fresh-process reload. Pass `-PreviousRepeat` with a trusted v7 repeat.max to check its 2,660 faces.

Run `./scripts/test-max2027.ps1 -Test variants` to capture a Max box and edited mesh, delete the source, verify the rebuilt UV and material ID, then generate the mosaic example. The fixture checks weights, UV seams, both rendered colors and a fresh-process reload. Pass `-PreviousMotif` with a trusted v8 motif.max to verify legacy data.

Run `./scripts/test-max2027.ps1 -Test surface` to check physical projection, independent channels, seeded material choices, undo, clone, invalid input, Scanline rendering, reload and captured overrides. Supply `-PreviousVariants` with a trusted v9 variants.max to check migration. The pattern fixture also verifies texture scale across six system-unit settings.
