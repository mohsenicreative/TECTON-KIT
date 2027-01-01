# TECTON KIT · Visual guide

[Project home](../README.md) · [Build for 3ds Max](max2027.md) · [First layout](../README.md#make-your-first-panel-layout) · [Troubleshooting](#troubleshooting)

Start with the geometry you want to keep editing. **Tecton Pattern** can use a closed outline, a path or a mesh. **Tecton Panel Grid** creates a rectangular array without a source object.

## Choose a surface

| [Follow a spline](paths.md#first-layout) | [Use mesh faces](direct.md#first-layout) | [Project an outline](conformance.md) |
| :---: | :---: | :---: |
| [![Circular wall with a raised band of panels](images/path.png)](paths.md) | [![Panels trimmed to a roof mesh](images/direct.png)](direct.md) | [![A separate pattern projected onto a sloping roof](images/conformance.png)](conformance.md) |
| Edit the **route** to change the wall. | Edit the **mesh** to change its perimeter. | Edit the **spline** independently of the roof. |

| Starting point | First step | What to watch for |
| --- | --- | --- |
| [Flat floor, wall or ceiling](pattern.md) | Apply Tecton Pattern to a closed, straight-sided spline. | Choose the local XY, YZ or ZX plane. Add a second closed loop to the same shape for a hole. |
| [Curved wall](paths.md) | Enable **Follow Path** on one planar line or Bézier path. | Width runs along the path. Height sets one course. Use rigid placement for boards that must stay flat. |
| [Mesh or selected faces](direct.md) | Apply the modifier directly to the mesh. | The result contains only panels. Keep a copy of the source if the substrate should render too. |
| [Separate projection target](conformance.md) | Apply the modifier to the spline and choose **Placement → Project onto Mesh → Pick Target Mesh**. | Inspect missed and multiple hits before refining the surface. |
| [Standalone grid](max2027.md#try-it) | Choose **Create → Geometry → TECTON KIT → Tecton Panel Grid**. | Use this for a rectangular array with fixed rows and columns. |

## Choose a pattern

Use [Built-in Patterns](pattern.md#browse-built-in-patterns) to filter by family, compare joint widths and inspect the panel proportions. **Compact** fits more patterns into the browser. **Zoom in** enlarges the selected sample. For custom meshes and repeat units, use Saved Patterns in the Pattern Editor.

## Try a preset

Draw a **900 × 600 mm** rectangle and apply **Tecton Pattern**. Open **Pattern & Size → Pattern Editor → Saved Patterns**, double-click **Pyramid relief**, then choose **Apply Pattern**. The rectangle fits three cells across and three down. Each cell has a base panel and a raised pyramid.

| [Pyramid relief](../presets/relief.tecton.json) | [Mesh variants](motifs.md#mesh-variants-and-materials) |
| :---: | :---: |
| [![Nine raised pyramids on rectangular panels](images/motif.png)](motifs.md#author-a-pattern) | [![Two pyramid shapes distributed across a tiled surface](images/variants.png)](motifs.md#mesh-variants-and-materials) |
| Edit one cell to change all nine repeats. | Give alternative meshes different weights. |

For masonry, open [Variable ashlar](../presets/ashlar.tecton.json) and change the seed to vary the blocks. For a smaller repeat, try the 100 × 100 mm [Faceted mosaic](../presets/mosaic.tecton.json). The [motif guide](motifs.md) covers canvas shortcuts, mesh capture and saving your own presets.

## Shape the pattern

| Goal | Where to go |
| --- | --- |
| Choose a bond, weave or geometric tile | [Pattern gallery and reference](pattern.md#pattern-reference) |
| Stagger rows, raise alternate panels or skip steps | [Repeat and clipping](pattern.md#repeat-and-clipping) |
| Leave a door, window or custom opening | [Architectural openings](openings.md) |
| Vary size, position, angle or density using a scene object or bitmap | [Influence Layers](distribution-design.md) |
| Place a door across a loop joint | [Wrapped openings](openings.md#cut-across-the-seam) |
| Diagnose a sharp junction | [Check thickness at folds](direct.md#check-thickness-at-folds) |
| Carry a layout across a folded sheet | [Folds and surface joints](direct.md#continue-a-pattern-around-a-fold) |
| Continue editing during a scan | [Background checks](inspection.md#check-in-the-background) |
| Check clearances, self-intersections and small panels | [Check finished panels](inspection.md#check-finished-panels) |
| See the reach of a layer or find overlapping panels | [Heatmaps and viewport guides](inspection.md) |

### Try a movable relief

1. Place a **Point** helper near a panel. Open **Distribution & Influences → Influence Layers** and add a **Pivot / helper** layer.
2. Choose **Pick in viewport** and click the helper. Set the radius to **500 mm**, the falloff to **Smooth** and the **N** scale delta to **−80%**.
3. Click **Apply**, then move the helper. At the center, panels retain 20% of their original thickness. At 250 mm they retain 60%. Beyond 500 mm they keep their original thickness.

Use **Influence Weights** to see the falloff. If a shifted panel crosses an opening, enable **Clip After Transforms**. Captured mesh elements must fit whole.

## Finish the surface

| [Edges and normals](edges.md) | [UVs and materials](surfaces.md) |
| :---: | :---: |
| [![Rounded panel rims with two checker materials](images/edges.png)](edges.md) | [![Teal and orange checker textures with varied rotation and scale](images/surface.png)](surfaces.md) |
| Try a 2 mm round, four segments and 35° smoothing. | Set physical repeats, then vary rotation, scale and offset. |

## Edit a dense layout

| What you want to do | Choose in **Viewport & Performance** |
| --- | --- |
| Move a helper or adjust a spline | **Progressive** shows a sample while you edit. Start with a sample limit of 256 and let the full layout settle. |
| Navigate a large scene | **Nitrous** keeps the full mesh in the stack and switches distant layouts to wire bounds. |
| Export, collapse or add a modifier above the layout | Resume generation, switch to **Full** and turn off viewport draft so the next operation receives the complete mesh. |

For [curved panels](paths.md#reusing-curved-panels), keep the path fixed while adjusting a local influence. A change to the path itself requires a fresh sweep.

When editing several modifiers, try **Progressive**. Changes replace pending previews. Automatic completions can [share a redraw](performance.md#v31-shading-and-redraws). Use **Full** to inspect every cut before rendering.

With a small panel cache, change the same rows a few times and watch the panel reuse counter. Switching to other rows can briefly reduce reuse while the cache adapts. A mix of simple and detailed pieces can show many hits while still spending most of the time rebuilding rounded edges. Compare edit time as well as [reuse counts](performance.md#v30-mixed-panel-pressure). If memory is tight, lower **Panel cache MB**. Setting it to zero disables reuse. Hold **Esc** during a foreground rebuild to cancel, then release it and edit a setting to retry.

For projected layouts, turn off projection guides and set Preview Layer to zero to allow [background refinement](performance.md#viewport-detail). See [cache settings](performance.md#workers-and-memory) if repeated edits remain slow.

## Troubleshooting

**The layer editor says the frame or layers changed.** Return to the frame where you started, or use **Reload layers** to discard pending edits and work from the current scene. If the rollout names a slot, replace the source or mute that numbered row. See [Recover an edit](distribution-design.md#recover-an-edit).


| Symptom | First check |
| --- | --- |
| The modifier leaves the original spline visible | Check the selected plane and the [boundary validation messages](pattern.md#if-the-shape-passes-through-unchanged). |
| A layer seems to have no effect | Solo the row and inspect its [weights](inspection.md#inspect-an-influence). Earlier layers can remove panels before this row runs. |
| Editing feels slow | Try [Progressive mode](performance.md#viewport-detail) and lower the sample limit. Use **Full** before collapsing or exporting. |
| The expected controls are missing | Restart Max with the [workspace configuration](max2027.md#launch-with-a-workspace-build). An older module may already be loaded. |

## Developer resources

[Requirements](compatibility.md) · [Build and verification](development.md) · [Architecture](architecture.md) · [Roadmap](roadmap.md) · [Contributing](../CONTRIBUTING.md)

Created by **Mohammadreza Mohseni** · [mohsenicreative.com](https://mohsenicreative.com/) · [Contact](https://mohsenicreative.com/links)
