# Influence Layers

[Visual guide](README.md) · [Movable relief example](README.md#try-a-movable-relief) · [Inspect weights](inspection.md#inspect-an-influence)

Open **Distribution & Influences → Influence Layers** on Tecton Pattern. Add a row, choose a source and set a transform or presence rule. A new row keeps every panel and applies zero change. Duplicate gives the copy its own random stream. Use Up and Down for order. Mute leaves the reference in place. Solo evaluates only marked rows, with mute taking precedence. Neither changes node visibility. **Apply** updates the viewport and leaves the draft open. Each successful apply is one Max undo step. **OK** saves pending changes and closes. **Cancel** discards changes made since the last Apply. Save errors appear inside the editor so the draft remains available.

## Recover an edit

You can use the Max viewport while the editor stays open. If you undo a layer change, change frames or edit the same layers elsewhere, the next **Apply** checks the current frame and layer values. A conflict leaves the scene unchanged and keeps your draft visible. **Reload layers** discards unapplied changes and opens the current scene values. To keep the draft after scrubbing, return to the original frame before applying. The check covers layer settings, order, node handles and bitmap paths. It cannot detect changes to the contents of a file at the same path.

A failed source can show **Layer N** in the rollout. Match N to the number beside the row, even after reordering. Pick a replacement node, browse to a readable bitmap or mute that row. A bitmap must resolve through Max’s asset system. A missing file may otherwise appear as a placeholder. Reassign a restored map to trigger reevaluation. MAXScript exposes `lastLayerIssue` after evaluation. Values 1–16 identify a failing slot. Zero means there is no slot-specific diagnostic. Also inspect `lastEvaluation` for stack-wide errors.

On smaller displays, scroll the list and controls inside the window. Apply, Reload layers, OK and Cancel stay outside that scrolling region.

For a spline, pivot, helper or camera choose **Pick in viewport** and click the source. Right-click to leave pick mode. The menu contains referenced and newly picked nodes, avoiding a scan of the entire scene. Use a separate source that does not depend on the target modifier. For scripted transfers, TectonMotifs.copyLayers sourceModifier targetModifier copies the layer settings and source references through the same save function. It returns false for a cycle or an active undo hold.

Try **Random lift** to vary panel elevations, **Scatter** to remove panels by seeded weight, or **Grid gaps** for a repeating mask. Each adds an editable row. The inspector shows the inputs for the selected source. Expand **Edit falloff and seed** to adjust the response curve, start and end. The [preview](edges.md#draft-previews) shows the whole draft stack. Use Solo to inspect one row.

For example, add a Pivot / helper layer, select a point helper, set the radius to 500 mm, choose Smooth and set the N scale delta to −80%. Panels at the helper shrink to 20% thickness. At 250 mm they keep 60%. Beyond 500 mm they remain unchanged. Add a second Bitmap layer with Threshold to remove panels where the map is dark.

Select a row and click **Influence Weights** to inspect [influence heatmaps, viewport guides and overlap diagnostics](inspection.md). Preview Layer uses the number on the layer, independent of list order.

In [Follow Path](paths.md), local U spans the path and local V rises from it. Project local helpers and spline endpoints onto the path with **Unwrap local influences**. Closed loops use the shorter distance across the seam.

## Weights and presence

Each row samples the original, uncut panel center once. Sampling stays fixed as earlier transforms move the panel. World uses the target transform and surface elevation. Surface uses local U, V and normal N before pattern rotation. Choose UV, VN, NU or 3D for spatial sources, corresponding to world XY, YZ, ZX or XYZ.

| Source | layerType | Weight |
| --- | ---: | --- |
| Uniform | 1 | Constant level from 0 to 100% |
| Grid | 2 | Product of triangular waves on projected axes. Peaks occur at multiples of the period in mm |
| Random | 3 | Repeatable value from the panel key, row slot and seed |
| Bitmap | 4 | Linear luminance fitted to the projected boundary box with clamped bilinear sampling. A collapsed dimension samples the midpoint. 3D uses the first two axes |
| Spline | 5 | One at the nearest guide, falling to zero at the radius. Curves use 16 chords per curved piece |
| Pivot / helper | 6 | Same distance rule at a node pivot |
| Camera depth | 7 | One at the camera plane, fading to zero at the forward depth limit in mm. Behind-camera weight is zero. No view frustum test |

Falloff start and end remap the range to 0–1. End must exceed start. Choose Linear, Smooth (smoothstep) or Step (midpoint), then optionally invert. This controls transition width in weight space. Image blur would require a separate filter.

Chance defaults to 100%. A skipped row leaves the current result alone. Zero chance bypasses source evaluation. Presence can keep every surviving panel, keep weights ≥0.5, use ordered 4×4 Bayer dithering or use a seeded probability. Chance, source noise and probability use independent streams. A rejected panel stays absent. Base density and height variation run first.

## Transforms and limits

Scale uses additive percentages from −99 to +900 per axis. Zero preserves size. Translation uses mm and rotation uses degrees. Each row multiplies its deltas by the weight, scales, rotates in X/Y/Z order and translates relative to the nominal base center. Later rows can rotate and scale earlier offsets. Normal scaling anchors the underside. Normal translation moves it. By default minimum cut and clipping precede all poses. [Repeat and clipping](pattern.md#repeat-and-clipping) can move both operations after the pose. This removes overhang while allowing overlap between neighboring pieces.

At most 16 slots, 1,024 segments per guide, 8,388,608 guide checks and 32 MiB of new grayscale snapshots, up to 4096 × 4096 per bitmap. Host decoding and cache storage are separate. Active missing or invalid sources return −14 and preserve the input. Mute or repair the affected row. Keep bitmap files available when moving scenes. Avoid instanced stacks across differently transformed nodes pending broader validation.

## MAXScript

Tabs are one-based. Set layerType to zero for unused slots. Slots break ties in layerOrder. The editor clears removed references. When scripting, clear unused layerNode and layerMap entries explicitly. Layer controls are static. Animate the guide or camera to vary its field.

~~~maxscript
(
local pat = $.modifiers[1]
pat.layerType[1] = 1
pat.layerLevel[1] = 50
pat.layerScale[1] = [0,0,-80]
)
~~~

| Tabs in parameter ID order | Meaning |
| --- | --- |
| layerType, layerOrder, layerMuted, layerSolo | Source ID, rank and two 0/1 flags |
| layerChance, layerSeed, layerWorld, layerProjection | Percent, nonnegative seed, world flag and 0–3 for UV, VN, NU, 3D |
| layerLow, layerHigh, layerCurve, layerInvert | Start and end percent, 0–2 for linear, smooth, step and an invert flag |
| layerLevel, layerSelection, layerRadiusMM | Uniform percent, 0–3 for keep, threshold, ordered, probability and distance or period |
| layerScale, layerMoveMM, layerTurn | Point3 deltas per axis |
| layerNode, layerMap | Node and standard Bitmap references |

[ADR 010](decisions/010-layers.md) records persistence and migration. Possible extensions include independent sampling and transform frames, grid phase, along-spline coordinates and camera frustum masks.
