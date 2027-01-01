# Layout diagnostics and spacing

[Visual guide](README.md) · [Influence Layers](distribution-design.md) · [Viewport detail](performance.md#viewport-detail)

## Inspect an influence

Open **Distribution & Influences → Influence Layers**, add **Random lift** and select **Influence Weights**. Switch between the 3D and top views. Increase the transform to see the result and change falloff to see how the selection responds.

![Offscreen Qt layer editor showing sampled weights](images/weights.png)

The color ramp shows the selected layer after falloff and inversion. Blue means 0%, green 50% and red 100%. A zero weight leaves the transform unchanged. Chance can skip the entire layer for a panel. Muted or solo-excluded rows are inactive. Skipped and inactive panels use gray, with separate totals. Pink dots mark rejection by this layer. Purple marks candidates blocked by base density or earlier layers. Counts are taken before clipping. Surviving panels are colored on the final geometry, so a later layer can still remove a panel. Use Solo to isolate a layer.

## Show guides in 3ds Max

After applying the dialog, set **Preview Layer** in Distribution to the number printed on the layer. Zero turns guides off. Keep the modifier selected. Gold follows the original outline and holes. Colored crosses represent nominal sample centers, with red overriding weight for possible overlaps. Pivot and spline guides include radius rings. Splines show their sampled segments and rings at the two ends. A camera guide shows the forward depth range. The last evaluated instance owns the overlay, limited to about 8,192 segments.

The overlay is transient. It adds no geometry to saved or rendered meshes. The plugin rebuilds it on evaluation. MAXScript exposes guideSlot (0–16), guideLineCount, overlapPairs and guideCacheHits. Read the latter three after evaluating the node. A pair count of −1 means unavailable or disabled and −2 means the scan ran out of work.

## Check clearances

Click **Overlaps** in any of the three preview dialogs. Try a positive scale delta across neighboring panels. Red marks both members of a possible collision. This check compares the final 3D extents, face normals and edge directions after transforms. Mere contact is allowed. Split or concave pieces, openings and captured meshes can give extra warnings because each panel is tested as one envelope. Flat sheets without thickness can escape detection. A partial scan leaves some pairs unchecked. This preview leaves the generated panels unchanged.

## Control preview cost

Rapid edits on evaluated scenes trigger a simplified wireframe draft without rim geometry, explicit normals or overlap checks. Once input pauses, the full preview replaces it. Choose **Manual** to pause automatic updates and **Refresh** to inspect the current draft. View and analysis buttons also request an immediate update. The draft stays inside Qt. The modifier always builds full geometry. Complex layouts can still exceed the [preview budget](edges.md#draft-previews).

## Space rows

Open **Repeat & Clipping**. These options work independently of cycle length.

| Control | MAXScript | Behavior |
| --- | --- | --- |
| Main gap | gapMM | U joint and default V joint |
| V joint | gapVMM | Zero follows U. Otherwise 0.1–10,000 mm |
| Row shift | rowOffsetPercent | −100 to 100% of horizontal pitch per signed row, wrapping at a full pitch |
| Fit whole rows and columns | fitPanels | Resize aligned, unrotated panels to fill the boundary box, preserving joint widths |

For 240 × 190 mm panels on a 1,000 × 800 mm rectangle with U and V joints of 20 and 40 mm, Fit produces four columns and four rows of 235 × 170 mm panels. A 50% shift then moves alternate rows by half the fitted 255 mm pitch. Offsets, openings and nonrectangular boundaries can still produce cuts.

Separate joints and percentage shifts apply to rectangular row layouts including diagonal, checker and fractional bonds. They add to the built-in row shift. Interlocking patterns and motifs keep their native spacing. Settings remain stored when a different layout hides them. Reset clears them. The placement step precedes layer transforms and clipping.

## Check finished panels

1. Select the modifier and turn on **Diagnostics → Check 3D Overlaps**. Leave **Preview Layer** at zero for conflict marks alone. Red crosses flag panels in the evaluated layout. Red triangle outlines identify the first faces that demonstrate each conflict, up to 3,072 edge segments. Containment can highlight a triangle on the inner mesh alone. The outlines are diagnostic examples and do not trace the whole intersection.
2. Set **Clearance (mm)** to the desired joint. Zero allows touching. A 20 mm joint passes a 20 mm check and fails a 21 mm check. The explicit check measures distances between triangle features. For example, offsets of 3 and 4 mm at a corner leave 5 mm of clearance. A 5 mm setting passes and a 5.1 mm setting flags the pair.
3. Set **Min Vol. (cm3)** to flag small solids after clipping and deformation. Zero skips volume checks. Use closed meshes with consistent winding. [Minimum cut](pattern.md) still controls small cuts in the flat layout.
4. Review the marks before enabling **Remove Overlaps + Small**. It also enables checking. Small panels go first. Among remaining conflicts, the panel with the lower minimum X in generated coordinates wins, with generation order breaking ties. The option affects rendering and baking. Clear it to restore the layout.

Both options default off. They force full evaluation, so dense scenes may respond more slowly. The preview dialogs keep the faster envelope check. If a panel sits inside an opening, the preview may flag it even when the finished check confirms a clear gap to the rim.

Use closed, consistently oriented solids for containment. The check covers panels on the same modifier. A self-intersection warning can mean that faces pierce one another, intersect along a matching chord or overlap across an area on the same plane. Two adjacent triangles can share an edge without triggering a warning. Self-intersection alone never removes a panel. Grazing contacts, ambiguous boundaries and nearly degenerate triangles can still escape detection.

The explicit check reuses the most recent spatial index when consecutive comparisons share the same larger panel. It recognizes axis-aligned boxes from their six triangulated sides, skips their internal crossing test and uses their bounds for containment. When the index would exceed its 16 MiB allowance, the scan compares triangle bounds directly. A dense panel or many surrounding panels can still exhaust the work budget. Isolate a smaller part of the layout and repeat the check if the count is −2. See the [collision measurements](performance.md#v37-collision-checks).

MAXScript exposes `checkPanels`, `panelClearanceMM`, `minimumVolumeCM3` and `resolvePanels`. Evaluate the node before reading `overlapPairs`. Check mode counts conflicting pairs. Removal mode counts the conflicts encountered while choosing survivors. Read `selfIntersectingPanels` with the explicit check enabled for the number of affected panels, counted once each. Self-intersection and volume flags are independent of the pair count. A partial scan (−2) cannot apply a partial removal. An empty result follows the modifier’s usual empty-output behavior.

### Check in the background

Enable **Check 3D Overlaps**, then **Check in Background** for interactive edits. The mesh appears first. The current modifier receives the overlay when analysis finishes. Changing a parameter or deleting the modifier cancels the pending check. Keep background checks off for scripts that need the count immediately.

The modifier reuses previously clear panels when the clearance, face range, triangle indices and positions match. It retests pairs involving changed or previously flagged panels. A change to minimum volume still runs the volume test. A complete prior scan is required. Use **Clear Caches** to discard retained results.

The snapshot payload must fit the smaller of the panel cache allowance and 64 MiB. A busy worker queue, unavailable cache space or evaluation outside the interactive main thread can cause a synchronous check. Removal, baking and rendering always wait for the result. The existing full-detail evaluation still generates geometry before submitting the check.

| MAXScript property | Meaning |
| --- | --- |
| `backgroundChecks` | Request background analysis. Off by default. |
| `checkPending` | 1 while the current scan awaits publication. |
| `checkedPanelsReused` | Previously clear panels whose geometry matched. |
| `conflictEdgeCount` | Diagnostic edge segments collected for conflicts. |

For an existing scene, select one node whose top modifier is Tecton Pattern. This example enables a 5 mm check without removing panels.

```maxscript
(
    local patternMod = $.modifiers[1]
    patternMod.backgroundChecks = false
    patternMod.resolvePanels = false
    patternMod.checkPanels = true
    patternMod.panelClearanceMM = 5
    local evaluated = snapshotAsMesh $
    format "Pairs %   Self-intersecting panels %\n" patternMod.overlapPairs patternMod.selfIntersectingPanels
)
```

## Path layouts

In [Follow Path](paths.md), the gold guide follows the input route. The editor marks the start in coral. The layer preview uses curved geometry and the viewport marks each candidate at its mapped position. Overlap checks compare swept panels. Wide panels spanning many bends may give extra envelope warnings. The path editor can also use Manual and Refresh.
