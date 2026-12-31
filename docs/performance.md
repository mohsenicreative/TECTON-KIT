# Working with large panel layouts

Open **Performance and instances** on Tecton Floor v18. Start with **Auto**, a **Box limit** of 1,000, **Workers** at 0 and **Panel cache MB** at 16. For accurate modeling, switch back to **Full** and turn off the separate viewport draft option.

## Viewport detail

| Mode | Result |
| --- | --- |
| Full (default) | Full detail unless viewport draft is enabled |
| Auto | Estimate panel count from the footprint and pitch or motif cell. Above one quarter of the box limit use draft. Above the limit use boxes |
| Boxes | Use up to the box limit in grouped axis-aligned bounds, even for small layouts |

Draft skips edge finishing and procedural surface settings and relaxes path tolerance. It also sets mesh projection subdivision to zero. Boxes group consecutive panel ranges after draft generation. They can span gaps, openings or bends. They reduce drawing and mesh transfer costs. The initial layout and projection can still be expensive. Auto is an estimate, especially with low density, selected faces or long winding paths. The box limit accepts 1–20,000.

**Before collapsing, exporting, snapshotting or modeling above the modifier**, resume generation, select Full and turn off viewport draft. These operations can consume the viewport mesh. Rendering and instance baking request full detail independently.

Use **Pause viewport generation** to make several edits while seeing the input object. Resume to rebuild. Hold **Esc** during a foreground viewport evaluation to request cancellation. Checks occur at work boundaries. A long individual operation can delay the response. A paused or cancelled evaluation reports -23 and passes through the source. Release Esc and edit a setting to retry.

In the Qt preview, rapid edits or a previous full refresh over 120 ms trigger a quick draft before the full refresh. Slow previews wait 300–800 ms after an edit. Manual preview remains available for expensive scenes.

## Workers and memory

- **Workers** includes the caller. Zero automatically chooses up to eight, one keeps work serial, and two through eight set an upper bound. Fewer than 128 pending panel jobs use one worker. Simple rectangular generation can take a separate serial path.
- **Panel cache MB** retains an estimated 0–128 MiB of panel data per modifier. Zero disables retention of panel, projection and distance data. **Clear caches** releases these three snapshots. The positive limit applies only to panel storage. Working memory, scene geometry, projection and distance data, and editor previews are separate.
- Repeating an edit can reuse unchanged panel jobs. Distribution sampling, ordered assembly, bending or projection and conversion can still run. Changing a boundary, a shared surface setting or the ordering of candidates can require a larger rebuild. Counters describe panel jobs, so a simple layout can show zero jobs.

## Bake native instances

Put Tecton Floor at the top of the object stack. With no other edit in progress, click **Bake instances...**. The command adds up to 4,096 full-detail panel nodes at the current time. Undo removes the batch in one step. The original stays in place. Hide it before rendering the baked version to avoid coincident geometry.

Translated copies with identical geometry, visible edges, normals, smoothing, map channels and face material IDs share a base object. Cuts, rotations, mapped UV offsets and even small coordinate differences can produce unique meshes. The new nodes inherit the source material. Their geometry is a snapshot. Later changes to the modifier do not regenerate them.

## MAXScript

With a Tecton Floor object selected and the modifier on top, try the following in a development scene.

~~~maxscript
(
local pat = $.modifiers[1]
pat.viewportQuality = 1  -- 0 Full, 1 Auto, 2 Boxes
pat.proxyLimit = 1000
pat.workerCount = 0
pat.panelCacheMB = 16
pat.pauseGeneration = false
local previewMesh = snapshotAsMesh $
format "Detail % workers % built % reused % cache KB %\n" pat.lastPreviewDetail pat.lastWorkerCount pat.panelsBuilt pat.panelsReused pat.panelCacheKB
-- TectonMotifs.clearCaches pat
-- TectonMotifs.bakeInstances $
)
~~~

The last detail code reports 0 for full, 1 for draft and 2 for boxes. The two commented commands explicitly clear caches or add nodes. Baking returns the number of created nodes, or zero on failure.

## Reproduce the measurements

Run the built floor_tests executable with execution_benchmark. This CPU fixture generates 960 rounded panels with explicit normals, two map channels and material IDs, totaling 34,560 triangles. Each mode checks geometry and attributes against the serial reference. The cache allowance for this benchmark is 64 MiB.

Median milliseconds across five RelWithDebInfo runs on each toolchain.

| Mode | MSVC | GCC |
| --- | ---: | ---: |
| 0 · Serial reference | 43.08 | 12.49 |
| 1 · One worker, cold cache | 46.64 | 14.91 |
| 2 · Four workers, cold cache | 14.42 | 5.97 |
| 3 · Warm cache | 2.49 | 1.87 |

These local measurements exclude Max scene evaluation, conversion, display and rendering. The one-worker result includes scheduling and cache construction. Use the [Batch runner](max2027.md) with -Test performance to verify incremental updates, render parity, instance sharing and saved settings. See [ADR 022](decisions/022-execution.md) for the execution contract.
