# Design a repeating motif

[Visual guide](README.md) · [Try a preset](README.md#try-a-preset) · [Canvas controls](#browse-and-edit) · [Mesh variants](#mesh-variants-and-materials)

A motif is one repeated cell. Its pitch sets the distance to the next cell along the surface U and V axes. Each element has its own size, angle, elevation and optional mesh.

![Nine cells of the relief preset rendered in Max, each with a panel and a four-sided pyramid](images/motif.png)

The [relief example](../presets/relief.tecton.json) repeats a 300 × 200 mm cell over a 900 × 600 mm rectangle. Each cell has a 20 mm panel and a 60 mm pyramid raised 5 mm. The [ashlar example](../presets/ashlar.tecton.json) mixes four blocks with seeded variation.

## Browse and edit

Open **Pattern Editor → Saved Patterns**. The development build starts in the repository [presets folder](../presets). Choose a different folder to browse personal presets. Search matches names, filenames, pitches and the words **mesh** or **panel**. Double-click a card to load it into the draft. Use **Refresh** after editing files outside Max.

The library scans one folder, skips symlinks and stops at 128 files or 32 MiB of preset data. Invalid files and designs exceeding the drawing budget are skipped. Use **Load Pattern** to open an individual valid file directly. Cards show the plan view at the current seed. Colors help distinguish material IDs and selection. Assign materials in Max for the rendered appearance.

| Canvas action | Result |
| --- | --- |
| Click a footprint | Select the topmost element at that location. Use the list for overlapping or disabled elements. |
| Drag | Translate the selected element and all its repetitions in U and V |
| Shift + drag | Change width horizontally and depth vertically about the base center |
| Ctrl + horizontal drag | Rotate by one degree per pixel |
| Numeric fields | Set exact dimensions, elevation, axis reductions and rotation |

## Author a pattern

1. Apply [Tecton Pattern](pattern.md) to a closed planar spline. Click **Pattern & Size → Pattern Editor**. The first draft uses the current rectangular dimensions and gap. **Load Pattern** opens an existing `.tecton.json` in the draft.
2. Set **Cell U** and **V**. The dashed rectangle shows one cell. The preview shows neighboring cells and the current seed before scene rotation, repeats and layers. It is a plan view, so elevation changes can be invisible.
3. Add, duplicate, disable or remove elements. **Base center** measures U and V from the lower left of the cell and N from the surface. The rotation turns around that center. Elements can cross cell edges and overlap. Spacing comes from positions, pitch and sizes. The standard width, depth, thickness and gap controls are inactive while using the motif.
4. Set **Max reduction** independently per axis. For example, 25% on a 200 mm width gives widths from 150 to 200 mm. Dimensions have a 0.1 mm floor before scene effects. Change the distribution seed to resample. Cell coordinates, stable element IDs and seed determine the result. Changes to sibling elements leave existing samples intact.
5. **Save Pattern** writes the draft immediately. **Apply Pattern** applies the design to the scene. Cancel discards scene edits and leaves any explicitly saved file intact. Choosing a built-in pattern keeps the last applied motif available in the designer. Loading another preset replaces the draft.
6. Apply [repeats](pattern.md#repeat-and-clipping) to cells and [layers](distribution-design.md) to individual elements. Origin, plane, angle, seed, minimum cut, repeats, clipping, density, height effects and layers belong to the modifier. Reusing the file in another scene can give a different result with different settings.

## Capture geometry

Click **Pick mesh in viewport**, click the source, then choose **Capture mesh** to replace the selected panel with a static triangle snapshot at the current time. Use geometry with nonzero object-space X and Y extents. Bake node transforms into the mesh first if they should affect its orientation. Each bounding-box axis is independently fitted to the element size. A flat XY source stays flat. Capture again to update it, or use **Convert to panel** to discard the snapshot.

The file contains geometry, edge visibility, face material IDs and UVW data on channels 1–4 when present. It omits node links, animation, other mapping channels, custom normals, smoothing groups, shader graphs and texture files. Check redistribution rights before sharing a preset. Validation checks triangle structure and indices. It does not repair nonmanifold or self-intersecting geometry.

Panels are cut to the spline. Mesh elements are placed whole if their projected bounding box fits, including around holes. This can omit a narrow or concave shape that would otherwise fit. By default the test precedes layer transforms, so moved elements can overhang. Enable **Clip After Transforms** to test the posed box instead. Minimum cut checks both projected base edge lengths for meshes.

## Mesh variants and materials

![Seeded teal and orange pyramid tiles rendered in 3ds Max](images/variants.png)

[Faceted mosaic](../presets/mosaic.tecton.json) uses two pyramids with different peaks and material IDs. The image shows a 1,000 × 800 mm spline with seed 71 and a two-slot Multi/Sub-Object material. The [automated scene](../tests/max2027/variants.ms) creates the material and reproduces the render.

1. Capture the first mesh. Choose another scene node and click **Add variant**. Each element holds up to eight choices including the first. **Capture mesh** replaces just the current choice. **Convert to panel** removes every choice from that element.
2. Select each mesh in the list and set **Weight** between 0 and 10,000. Weights of 3 and 1 give probabilities of 75% and 25%. Individual layouts can differ from those proportions. Zero disables a choice. Keep at least one positive weight. Choice order matters.
3. Set the element size. Every choice fits that same envelope. Change the pattern seed to resample. Weight edits leave the dimensions and distribution samples unchanged.
4. Assign a Multi/Sub-Object material to the target node with IDs matching the source faces. The preset stores the slot numbers. UVW vertices are independent of geometry indices, preserving seams and values outside the unit square. When mapped and unmapped faces coexist, unmapped faces use a shared zero coordinate.

[UV and materials](surfaces.md) can generate missing channels and override captured assignments. Surface settings are per modifier. The file holds the original captured maps and IDs.

### Automated capture

With v38 loaded, select a mesh or convertible object in Max. This example creates a modifier without applying it to the source.

~~~maxscript
localPattern = TectonPattern()
snapshotData = TectonMotifs.capture $
if snapshotData.count > 0 do (
    localPattern.motifData = snapshotData
    localPattern.patternID = 20
)
~~~

Capture returns a single-element JSON string using the default cell and size, or an empty string on failure. The command evaluates the node at the current time without changing it. The interface becomes available when the module loads, which may be deferred until the first modifier is created.

## File and scene contract

UTF-8 JSON, maximum 2 MiB. See [ADR 012](decisions/012-motifs.md) and [ADR 013](decisions/013-variants.md). Scene parameter `motifData` holds the same document. No file is needed to reopen the scene. A missing or invalid document with `patternID = 20` preserves the input shape and sets `lastEvaluation` to −16.

| Field | Contract |
| --- | --- |
| format, version | `tecton-motif`, integer 2 on save, or 3 when a mesh contains channels 2–4. Versions 1 and 2 remain readable |
| name | Nonempty after trimming, up to 80 UTF-16 code units, no control characters |
| cellMM | Two pitches, each 0.1–100,000 mm |
| elements | 1–32 entries, each with a unique integer id from 0 to 31 and Boolean enabled |
| centerMM, sizeMM | Three numbers each in U, V, N order. Centers within ±100,000 mm and sizes 0.1–100,000 mm |
| angle, variation | Degrees within ±360,000 and three reductions from 0 to 95 percent |
| choices | Optional array of 1–8 meshes with integer weight, vertices and faces. Omit for a panel. Version 1 uses a single mesh field without weights or surface data. |
| vertices, faces | XYZ triples in the unit box. Each face has three zero-based vertex indices and a 0–7 edge visibility mask. Bits 0, 1 and 2 correspond to AB, BC and CA. |
| materials | Optional ID per triangle, 0–65,535 internally. MAXScript displays IDs starting at 1. |
| uvw, uvw2, uvw3, uvw4 | Each channel is an optional object containing vertices and faces. Up to three UVW vertices per geometric triangle in total. Coordinates within ±1,000,000. One zero-based index triple per triangle. |

All elements and variants combined may store 8,192 vertices and 16,384 triangles. The generator considers up to 131,072 candidate addresses including margins. Oversized elements over a tiny pitch can exhaust this budget. Increase pitch or reduce reach. The [automated fixture](../tests/max2027/motif.ms) demonstrates MAXScript assignment and rendering.
