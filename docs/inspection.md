# Layout diagnostics and spacing

[Visual guide](README.md) · [Distribution layers](distribution-design.md) · [Viewport detail](performance.md#viewport-detail)

## Inspect an influence

Open **Distribution → Edit layers**, add **Random lift** and select **Weights**. Switch between the 3D and top views. Increase the transform to see the result and change falloff to see how the selection responds.

![Offscreen Qt layer editor showing sampled weights](images/weights.png)

The color ramp shows the selected layer after falloff and inversion. Blue means 0%, green 50% and red 100%. A zero weight leaves the transform unchanged. Chance can skip the entire layer for a panel. Muted or solo-excluded rows are inactive. Skipped and inactive panels use gray, with separate totals. Pink dots mark rejection by this layer. Purple marks candidates blocked by base density or earlier layers. Counts are taken before clipping. Surviving panels are colored on the final geometry, so a later layer can still remove a panel. Use Solo to isolate a layer.

## Show guides in 3ds Max

After applying the dialog, set **Guide slot** in Distribution to the number printed on the layer. Zero turns guides off. Keep the modifier selected. Gold follows the original outline and holes. Colored crosses represent nominal sample centers, with red overriding weight for possible overlaps. Pivot and spline guides include radius rings. Splines show their sampled segments and rings at the two ends. A camera guide shows the forward depth range. The last evaluated instance owns the overlay, limited to about 8,192 segments.

The overlay is transient. It adds no geometry to saved or rendered meshes. The plugin rebuilds it on evaluation. MAXScript exposes guideSlot (0–16), guideLineCount, overlapPairs and guideCacheHits. Read the latter three after evaluating the node. A pair count of −1 means unavailable or disabled and −2 means the scan ran out of work.

## Check clearances

Click **Overlaps** in any of the three preview dialogs. Try a positive scale delta across neighboring panels. Red marks both members of a possible collision. This check compares the final 3D extents, face normals and edge directions after transforms. Mere contact is allowed. Split or concave pieces, openings and captured meshes can give extra warnings because each panel is tested as one envelope. Flat sheets without thickness can escape detection. A partial scan leaves some pairs unchecked. The tool never moves or deletes panels to resolve conflicts.

## Control preview cost

Rapid edits on evaluated scenes trigger a simplified wireframe draft without rim geometry, explicit normals or overlap checks. Once input pauses, the full preview replaces it. Choose **Manual** to pause automatic updates and **Refresh** to inspect the current draft. View and analysis buttons also request an immediate update. The draft stays inside Qt. The modifier always builds full geometry. Complex layouts can still exceed the [preview budget](edges.md#draft-previews).

## Space rows

Open **Repeat and clipping**. These options work independently of cycle length.

| Control | MAXScript | Behavior |
| --- | --- | --- |
| Main gap | gapMM | U joint and default V joint |
| V joint | gapVMM | Zero follows U. Otherwise 0.1–10,000 mm |
| Row shift | rowOffsetPercent | −100 to 100% of horizontal pitch per signed row, wrapping at a full pitch |
| Fit whole rows and columns | fitPanels | Resize aligned, unrotated panels to fill the boundary box, preserving joint widths |

For 240 × 190 mm panels on a 1,000 × 800 mm rectangle with U and V joints of 20 and 40 mm, Fit produces four columns and four rows of 235 × 170 mm panels. A 50% shift then moves alternate rows by half the fitted 255 mm pitch. Offsets, openings and nonrectangular boundaries can still produce cuts.

Separate joints and percentage shifts apply to rectangular row layouts including diagonal, checker and fractional bonds. They add to the built-in row shift. Interlocking patterns and motifs keep their native spacing. Settings remain stored when a different layout hides them. Reset clears them. The placement step precedes layer transforms and clipping.

## Path layouts

In [Follow spline](paths.md), the gold guide follows the input route. The editor marks the start in coral. The layer preview uses curved geometry and the viewport marks each candidate at its mapped position. Overlap checks compare swept panels. Wide panels spanning many bends may give extra envelope warnings. The path editor can also use Manual and Refresh.
