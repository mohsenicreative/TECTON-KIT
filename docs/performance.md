# Working with large panel layouts

[Visual guide](README.md) · [Viewport detail](#viewport-detail) · [Workers and memory](#workers-and-memory) · [Bake instances](#bake-native-instances)

Open **Viewport & Performance** on Tecton Pattern v43. Start with **Progressive**, a **Box Limit** or **Sample Limit** of 256, **CPU Threads** at 0 and **Panel cache MB** at 16. For accurate modeling, switch back to **Full** and turn off the separate viewport draft option.

## Viewport detail

| Mode | Result |
| --- | --- |
| Full (default) | Full detail unless viewport draft is enabled |
| Auto | Estimate panel count from the footprint and pitch or motif cell. Above one quarter of the box limit use draft. Above the limit use boxes |
| Boxes | Use up to the box limit in grouped axis-aligned bounds, even for small layouts |
| Progressive | Show an evenly spaced sample of candidates after an edit, then request the complete layout after 350 ms of idle time |
| Nitrous | Keep full geometry in the stack. Use detailed instances at medium distances and cyan wire bounds at long distances |

**Nitrous** is intended for camera navigation. **LOD Limit (px)** compares the projected diagonal of the world bounding box at its center with a threshold (default 320, range 16–4,096). Increase it to switch to bounds sooner. On the way back, the more detailed mode resumes at 120% of each transition. Each threshold is based on the whole layout.

| At a 500 px threshold | Moving away | Moving closer |
| --- | --- | --- |
| Native mesh ↔ detailed instances | Below 1,500 px | At 1,800 px |
| Detailed instances ↔ wire bounds | Below 500 px | At 600 px |

**GPU detail MB** sets the estimated buffer allowance per evaluated layout (default 32 MiB, maximum 256 MiB). Zero disables the middle level. The allowance excludes the full Max mesh, wire buffers, CPU planning, driver overhead and render items still held by Max. Use **Clear Caches** to request a fresh evaluation. Visible geometry can immediately refill the cache.

At middle distance, exact translated copies share geometry. Separate prototypes preserve clipped shapes, per-corner normals, face IDs and UV seams on channels 1–4. Use the existing weighted IDs with a Max Multi/Sub-Object material to vary panel finishes. For a different texture placement on each panel, set panel UV mapping and adjust jitter and the surface seed. When too many panels have unique attributes, the planner packs their actual corner streams into batches by material. This costs more memory than sharing identical geometry. A panel using multiple submaterials, a missing or nested submaterial, unsupported streams or an over-budget layout uses native display. The planner accepts at most 131,072 placements, 128 batches and 2.5 million triangles. Unassigned nodes use a flat object color in the middle range.

Each view tracks its own previous choice. **Box Limit** or **Sample Limit** caps the number of boxes. Each box has twelve segments and can enclose multiple panels. Detailed display uses Max mesh materials. The wire preview ignores materials. Camera motion reuses the buffers. Each spatial group instances one unit wire box using local transforms. Fully visible wire groups can share one submission. Partial visibility and localized edits use separate chunks. Offscreen groups are skipped. A geometry edit replaces changed groups and reuses groups whose ordered bounds are identical. A substantial layout change can repartition the entire preview. This mode ignores viewport draft and still pays full geometry generation and mesh storage costs.

**Background refinement** applies to Progressive. Leave it enabled to compute the second pass on copied CPU inputs for eligible planar, path or projected layouts. Influence Layers and spline cutouts are copied on the host and checked again before publication. Projection uses a private copy of the target mesh, face selection and projection settings. The second pass can share the first sample’s read-only projection index. Changes to indexed geometry, relevant face selection or index settings force a rebuild. The first sample, guide displays and layer inspection run in the foreground. If the queue is full or a result cannot be reused, Max can finish the work synchronously. Conversion of the final mesh still runs on the host. A zero panel cache disables reuse and keeps background work available.

Automatic completions share a redraw when several modifiers finish close together. The first ready modifier starts an 8 ms timer. Other completions can join until the timer fires. This does not delay manual refinement. MAXScript exposes two process-wide counters on every Tecton Pattern modifier. Compare changes in `autoRefineRequests` and `autoRefineRedraws` over the same interval. Max can still redraw independently.

Progressive mode limits the first pass before panel construction. Sampled panels can be reused during refinement. If the entire layout fits under the limit, no extra pass is requested. A later parameter or input change supersedes an earlier timer. The sample is temporary and can omit small features or even miss all visible panels. The limit controls panel candidates, not triangle count. Lower it for expensive meshes. Refine now from MAXScript with TectonMotifs.refinePreview pat. The completed pass can still occupy the Max thread. Turn off the separate viewport draft option to refine to full detail.

Draft skips edge finishing and procedural surface settings and relaxes path tolerance. It also sets mesh projection subdivision to zero. Boxes group consecutive panel ranges after draft generation. They can span gaps, openings or bends. They reduce drawing and mesh transfer costs. The initial layout and projection can still be expensive. Auto is an estimate, especially with low density, selected faces or long winding paths. The box limit accepts 1–20,000.

**Before collapsing, exporting, snapshotting or modeling above the modifier**, resume generation, select Full and turn off viewport draft. These operations can consume the viewport mesh. Rendering and instance baking request full detail independently.

Use **Pause viewport generation** to make several edits while seeing the input object. Resume to rebuild. Hold **Esc** during a foreground viewport evaluation to request cancellation. Checks occur at work boundaries. A long individual operation can delay the response. A paused or cancelled evaluation reports -23 and passes through the source. Release Esc and edit a setting to retry.

In the Qt preview, rapid edits or a previous full refresh over 120 ms trigger a quick draft before the full refresh. The draft samples up to 512 candidates, except when displaying layer weights. Slow previews wait 300–800 ms after an edit. Manual preview remains available for expensive scenes.

## Workers and memory

- **CPU Threads** includes the caller. Zero (Auto) uses up to the detected logical processor count minus one, with a minimum of one. A custom value from 1 to 4,096 applies a lower ceiling. A 32-thread system can use 31 participants. This is a concurrency limit. Windows still decides where threads run.
- **Save your work before enabling Maximum Performance.** Only this checkbox can use the last logical processor on a multicore workstation. It overrides the worker setting and can make Max unresponsive. The opt-in resets when a saved scene is reopened. Leave it off when sharing the CPU with other demanding tasks.
- Worker threads persist across evaluations and are shared by layouts and Qt previews. Fewer than 128 pending panel jobs use one worker. Larger jobs allow a worker per 16 pending panels, subject to the CPU ceiling, concurrent work and a scratch estimate for captured meshes. The worker count reports assigned capacity. Cache hits need no panel workers. Simple rectangular generation can take a separate serial path.
- Full viewport meshes with at least 4,096 triangles can retain one extra conversion cache. Its array payload must fit both 64 MiB and 1/32 of currently available physical memory. All live modifiers together can reserve up to 256 MiB for conversion arrays. If a check fails, Max receives a complete conversion without caching. Set **Panel cache MB** to zero to opt out.
- **Panel cache MB** retains an estimated 0–128 MiB of panel data per modifier. Zero disables retention of panel, projection, distance and mesh conversion data. **Clear Caches** releases these snapshots. Available physical memory can reduce this setting to 1/32 of the current free amount. The positive limit applies only to panel storage. Working memory, scene geometry, projection and distance data, and editor previews are separate.
- If a full evaluation exceeds the panel allowance, v30 uses each panel’s estimated storage and prioritizes verified hits within each size pass. It searches uncached slots across up to 64 layout ranges before retaining recently changed pieces. The search rotates within ranges as editing continues. This can preserve work near the far end of a wall. It can also reduce the number of complete 256-panel assembly pages. A sampled preview can retain matching panels outside the visible sample.
- Repeating an edit can reuse unchanged panel jobs. Distribution sampling, ordered assembly, bending or projection and conversion can still run. Changing a boundary, a shared surface setting or the ordering of candidates can require a larger rebuild. Counters describe panel jobs, so a simple layout can show zero jobs.

## Bake native instances

Put Tecton Pattern at the top of the object stack. With no other edit in progress, click **Output → Bake Instances...**. The command adds up to 4,096 full-detail panel nodes at the current time. Undo removes the batch in one step. The original stays in place. Hide it before rendering the baked version to avoid coincident geometry.

Translated copies with identical geometry, visible edges, normals, smoothing, map channels and face material IDs share a base object. Cuts, rotations, mapped UV offsets and even small coordinate differences can produce unique meshes. The new nodes inherit the source material. Their geometry is a snapshot. Later changes to the modifier do not regenerate them.

## MAXScript

With a Tecton Pattern object selected and the modifier on top, try the following in a development scene.

~~~maxscript
(
local pat = $.modifiers[1]
pat.viewportQuality = 3  -- 0 Full, 1 Auto, 2 Boxes, 3 Progressive, 4 Nitrous
pat.backgroundRefinement = true
pat.lodPixels = 320
pat.detailCacheMB = 32
pat.proxyLimit = 1000
pat.maximumPerformance = false
pat.workerCount = 0
pat.panelCacheMB = 16
pat.pauseGeneration = false
local previewMesh = snapshotAsMesh $
format "Detail % workers % built % reused % cache KB %\n" pat.lastPreviewDetail pat.lastWorkerCount pat.panelsBuilt pat.panelsReused pat.panelCacheKB
-- TectonMotifs.clearCaches pat
-- TectonMotifs.bakeInstances $
)
~~~

The last detail code reports 0 for full, 1 for draft, 2 for boxes, 3 for a progressive sample and 4 for a Nitrous-capable mesh. The two commented commands explicitly clear caches or add nodes. Baking returns the number of created nodes, or zero on failure.

## Profiling a layout

The Performance rollout shows host generation and mesh conversion times in milliseconds. Use the read-only fields below for a breakdown. Start with a cold evaluation, then change only one setting. An edit to one UV channel should normally reuse index, position, normal and other unchanged UV buffers. Changes that reorder panels or alter topology can invalidate more streams.

The adapter retains one set of immutable streams per modifier. It compares their bytes before reuse. **Clear Caches** drops the retained generation and requests reevaluation. The hardware budget is an admission estimate. Matching also needs CPU copies of vertex data, and Max may still hold previous display items.

**Profile wire GPU ticks** is optional and off by default. It samples wire draws without waiting on the GPU. A result can arrive several redraws later or stay unavailable on unsupported devices. The public SDK does not supply a matching timestamp frequency and disjoint status here. Treat raw ticks as diagnostic only. They cannot establish elapsed milliseconds or be compared across devices. Shaded timing uses the host preparation clock.

### Reading preview diagnostics

| Read-only property | Meaning |
| --- | --- |
| `refinementState` | 0 foreground or idle, 1 submitted or awaiting publication, 2 consumed |
| `previewSegments` / `uploadedSegments` | Prepared and hardware-realized line counts for the evaluated preview |
| `previewUploads` / `previewDraws` | New instance batches for the evaluation and cumulative wire draw callbacks since the preview cache was created |
| `previewChunks` / `previewReusedChunks` | Spatial groups and how many reused existing instance data |
| `previewCulledChunks` / `previewInstances` | Offscreen groups and submitted box instances in the last view |
| `detailPrototypes` / `detailBufferInstances` | Cached triangle meshes and placements verified in SDK instance buffers |
| `detailCacheKB` / `detailUploads` | Estimated KiB and cumulative prototype uploads on the current evaluation |
| `detailUVMask` | Uploaded UV channels as bits 0–3. For example, 9 indicates channels 1 and 4 |
| `generationUS` / `conversionUS` | Host generation or retrieval and conversion of the evaluated mesh, in microseconds |
| `previewPlanUS` / `previewWireUS` | Proxy and detail planning, then preparation of wire chunks |
| `previewDetailUS` / `previewViewUS` | Last detailed batch preparation and last per-view callback in microseconds. These intervals can overlap |
| `previewItems` | Render items selected by the custom display path. Native display reports zero |
| `detailStreamHits` / `detailStreamWrites` | Reused and replaced position, normal, UV or index buffers on the last detail build |
| `detailStreamKB` | KiB of retained stream payload before SDK overhead |
| `detailPackedPanels` / `detailMaterials` | Panels combined into material batches and number of resolved submaterials |
| `sweptPanelsReused` | Finished panels reused along the same path, including split triangles and surface attributes |
| `assemblyPagesReused` | Unchanged groups of 256 panel jobs copied with triangle indices already adjusted |
| `fieldSamplesReused` | Anchors outside changed guide bounds whose layer stack did not need evaluation |
| `totalConversionKB` | Process-wide conversion array reservations in KiB across live modifiers |
| `meshCacheKB` | Conversion arrays retained in KiB, separate from panel and GPU storage |
| `reusedVertices` / `reusedFaces` | Converted positions and base faces copied during the latest evaluation |
| `wireGPUTicks` / `wireGPUSamples` | Last raw device delta and completed sample count with `profileGPU` enabled |
| `previewPixelSpan` | Estimated diagonal in viewport pixels before switching detail |
| `previewLOD` | 0 no decision, 1 detailed mesh, 2 wire bounds, 3 detailed instances. Reports the most recently evaluated view |

Use the [full-host camera test](max2027.md) to distinguish a prepared preview from a visible draw. The draw counter survives partial edits until the GPU cache is cleared. Segment counts represent equivalent edges after instancing. They measure work submitted through Nitrous, not GPU time or frame rate.

## Camera redraw measurements

Run `./scripts/test-nitrous.ps1` separately from Batch. The [full-host runner](max2027.md) uses a 10,000-panel layout with 200,000 triangles and a distant camera. After warming each mode it times three sets of 12 horizontal camera steps, including complete redraw and message processing. A v21 local 3264 × 1600 run took a median 98 ms in Full and 95 ms in Nitrous with 10,000 box instances and 32 batches. These figures describe scripted host time. The small difference may reflect run-to-run variation. They exclude the initial geometry build and do not predict interactive FPS.

The v22 run used the same 10,000-panel fixture and timed a second camera range. Medians for 12 redraws were 102 ms native and 94 ms wire at distance, then 100 ms native and 103 ms instanced at middle distance. The detail pass reused one mesh for all 10,000 placements. These results show no consistent redraw advantage. Check the intended scene before selecting a mode.

## Large scenes

Run `pattern_tests scale_benchmark` on each CPU build and `./scripts/test-nitrous.ps1` in a separate session. Both fixtures retain ten independent layouts with 10,000 panels each. The CPU test uses flat boxes (1.2 million triangles). The Max scene uses beveled panels (2 million triangles). The separate v24 fixture below measures a single modifier.

The local v23 CPU run measured the following medians per 10,000-panel layout. The planning columns compare runs before and after adding the exact consecutive-panel check on this fixture.

| Compiler | Build | Earlier planning | Updated planning |
| --- | ---: | ---: | ---: |
| MSVC | 13.22 ms | 14.34 ms | 1.77 ms |
| GCC | 9.81 ms | 6.62 ms | 1.08 ms |

In Max 2027.1 at 3264 × 1600, the ten layouts took 196 ms to set up and snapshot in the running session. Detail buffers held 100,000 placements and the estimated total was 12,550 KiB. Twelve camera redraws took a median 109 ms. For a single 10,000-panel layout, the distant comparison was 102 ms native versus 86 ms wire. The middle range was 95 ms native versus 101 ms detail. Results depend on materials, visibility, driver and host load. No universal frame-rate gain is established.

## One modifier with 100,000 panels

Use a 40 × 25 m rectangle with 95 × 95 mm panels, 5 mm gaps and no edge finishing. The 400 × 250 layout produces 800,000 vertices and 1.2 million triangles. The 131,072 candidate limit includes margins. The 64 MiB geometry payload limit still applies, so complex edges, maps or projection can reduce the achievable count.

Run `pattern_tests single_benchmark` with Auto workers. A one-step repeat invokes the scheduled generator. Each of 30 warm iterations checks the complete mesh against the first and requires 100,000 cache hits. Timings below are milliseconds on a Ryzen 9 9950X in RelWithDebInfo. Planning covers the CPU detail plan. Peak working set was sampled at roughly 25 ms intervals and includes the reference mesh.

| Compiler | Cold generation | Warm median / p95 | Warm plan median / p95 | Sampled peak |
| --- | ---: | ---: | ---: | ---: |
| MSVC | 87.21 | 67.55 / 70.39 | 16.23 / 17.03 | 208 MiB |
| GCC | 61.39 | 44.84 / 53.94 | 10.09 / 10.23 | 209 MiB |

The [Max camera test](../tests/max2027/nitrous.ms) uses one Tecton Pattern modifier, a point helper with a 175 mm radius, a 128 MiB panel cache and a 32 MiB GPU detail allowance. Run `./scripts/test-nitrous.ps1` with Max closed or in an independent session. In Max 2027.1 at 3264 × 1600 the final v24 run recorded the following times, in milliseconds.

| Evaluation | Host snapshot | Generation | Conversion | Reused panels |
| --- | ---: | ---: | ---: | ---: |
| Initial layout | 196 | 114.87 | 28.32 | 0 |
| Move helper | 171 | 109.99 | 8.21 | 99,976 |

Max reused 799,808 vertices and 1,199,712 faces. The fixture compared every position and triangle index against a cache-disabled rebuild and detected 192 changed vertices relative to the original. The panel and conversion caches reported 88,380 and 51,562 KiB respectively. Nitrous used one detailed prototype for 100,000 instances with an estimated 12,503 KiB detail payload. Twelve camera redraws took a median 110 ms over three samples.

The snapshot measurements are individual observations in a running host. They include work outside the two timed stages. Generation still evaluates fields and assembles the full result. The fixture measures one simple pattern and does not establish a general frame rate or a memory ceiling for Max.

### Local helper and spline edits

For dense layouts, increase **Panel cache MB** until the complete layout fits. The example above uses 128 MiB. Move a helper or edit a spline and check `fieldSamplesReused`. Changes to a guide or its radius can reuse anchors outside both its previous and current bounds. A long spline can cover a large region. If only some panels fit, the generator still visits every candidate and skips field work for matching retained pieces outside the edited area. On an unchanged unwrapped path, local nonperiodic guides and local image maps can use the same checks. Changes to world-space or periodic guides, and guide inspection, use regular sampling.

For bitmap layers, the dimensions, layer settings and projection must stay fixed. Changing a pixel reevaluates anchors that sample it, including neighbors reached through bilinear filtering. Max still reads the bitmap. Field snapshots are eligible when their pixel and guide arrays together fit a quarter of the panel allowance. Disabled layers in the stack can prevent this optimization.

After retaining individual pieces, spare panel memory can store groups of 256 panels. Each unchanged group at the same vertex offset can be copied into the output directly. Added or removed geometry can invalidate later groups. The group includes face-aligned smoothing data, explicit normals and edge charts. UV maps and material IDs follow each panel and its new face offset. Max still receives a complete mesh.

The v25 Max 2027.1 run on the same fixture took 156 ms for the initial snapshot and 85 ms for a helper move. The edit spent 40.29 ms generating and 6.60 ms converting. It skipped 99,968 field samples and reused 99,976 panels. Every position and triangle index matched a cache-disabled rebuild. Twelve redraws took a median 104 ms. These host results describe one workstation and one edit. The standalone `single_benchmark` alternates two helper positions and compares each result against the corresponding serial mesh. The table gives generation times across 30 moves with Max Batch closed. These timings exclude host conversion and display.

| Compiler | Median | p95 |
| --- | ---: | ---: |
| MSVC | 43.36 ms | 47.55 ms |
| GCC | 28.13 ms | 28.99 ms |

A second Max run took 159 ms initially and 84 ms for the same edit. The pressure test then added six 100,000-panel modifiers alongside existing reservations. Three retained conversion data and three bypassed retention. All six generated 1.2 million triangles each. Total conversion reservations reached 227,812 KiB. Disabling retention on one modifier allowed a previously bypassed modifier to cache its next evaluation.

### v26 cache comparison

Run `pattern_tests single_benchmark` to repeat the 100,000-panel helper edit with two cache settings. Timings are standalone generation in milliseconds across 30 alternating moves per setting, with Max closed. Every mesh matched its serial reference.

| Compiler | Panel allowance | Median | p95 | Field samples reused |
| --- | ---: | ---: | ---: | ---: |
| MSVC | 128 MiB | 31.64 | 37.46 | 99,968 |
| GCC | 128 MiB | 22.86 | 25.57 | 99,968 |
| MSVC | 16 MiB | 119.24 | 124.28 | 17,070 |
| GCC | 16 MiB | 80.54 | 87.78 | 16,787 |

A partial cache reduces field sampling but still needs to build missing geometry. The number of retained pieces depends on compiler and container overhead. Set the allowance per modifier with scene size and available memory in mind.

The Max 2027.1 camera test recorded 169 ms for the initial snapshot and 77 ms after moving the helper. Generation took 28.08 ms on that edit, and conversion took 6.82 ms. The layout reused 382 assembly pages and retained 122,360 KiB of panel data, up from 88,381 KiB in v25. The initial snapshot took longer than in the v25 run. The test compared every position and triangle index to a cache-disabled rebuild. Twelve camera redraws took a median 100 ms.

In `pattern_tests projection_benchmark`, 1,600 panels used a 204,800-triangle target. Median adaptive projection across five thickness edits took 397.64 ms cold and 68.22 ms with index reuse on MSVC, and 131.42 ms cold and 20.78 ms with reuse on GCC. The Max direct mesh fixture checks background index reuse separately.

### v27 finished panels

Run `pattern_tests execution_benchmark` to exercise a 1,380-panel open path with rounded edges, explicit normals, two UV channels, weighted material IDs and a 64 MiB cache. Each helper move reused 1,362 swept panels and three complete assembly pages. These are individual standalone CPU observations in milliseconds, excluding host conversion and display.

| Placement | Faces | MSVC edit | GCC edit |
| --- | ---: | ---: | ---: |
| Flexible | 50,480 | 7.91 | 5.70 |
| Rigid | 49,680 | 7.67 | 5.59 |
| Chord | 49,680 | 8.24 | 5.93 |

The initial flexible evaluation took 81.52 ms on MSVC and 34.54 ms on GCC. Every evaluation was compared with fresh serial output. Changing a route station or explicit normal settings forced new sweeps. The [Max path test](../tests/max2027/path.ms) uses a separate 23,604-face wall and checks 126 reused panels after a cache allowance change.

Three isolated v27 Max runs on the separate 100,000-panel plain layout recorded 82, 76 and 79 ms per helper edit. All three matched fresh geometry and passed the six-modifier cache pressure test. Twelve camera redraws took median times of 348, 366 and 365 ms, higher than the historical v26 result of 100 ms. Repeating the same fixture immediately with the preserved v26 binary took 361 ms. The difference from the earlier session remains unexplained. These measurements do not establish a viewport speedup.

## Reproduce the measurements

Run the built pattern_tests executable with execution_benchmark. This CPU fixture generates 960 rounded panels with explicit normals, two map channels and material IDs, totaling 34,560 triangles. Each mode checks geometry and attributes against the serial reference. The cache allowance for this benchmark is 64 MiB.

Median milliseconds across five RelWithDebInfo runs on a Ryzen 9 9950X with 32 logical processors. No Max Batch test ran during this measurement.

| Mode | MSVC | GCC |
| --- | ---: | ---: |
| 0 · Serial reference | 42.75 | 12.40 |
| 1 · One worker, cold cache | 45.88 | 14.80 |
| 2 · Four workers, cold cache | 14.10 | 5.48 |
| 3 · Warm cache | 2.55 | 1.58 |
| 4 · Eight workers, cold cache | 8.99 | 4.11 |
| 5 · Auto, 31 workers | 5.90 | 4.25 |
| 6 · Maximum, 32 workers | 6.23 | 4.33 |
| First pass, 96-candidate sample | 4.93 | 1.60 |
| Subsequent refinement | 5.37 | 4.05 |

Auto was fastest for cold MSVC builds on this fixture. GCC was slightly faster with eight workers. Maximum did not improve either result. Sampling reduced the time to the first result and increased total work if both passes ran. Each refinement matched the serial reference. The two CPU pass timings exclude the idle delay.

These local measurements exclude Max scene evaluation, conversion, display and rendering. The one-worker result includes scheduling and cache construction. Use the [Batch runner](max2027.md) with -Test performance to verify incremental updates, render parity, instance sharing and saved settings. See [ADR 022](decisions/022-execution.md) and [ADR 023](decisions/023-scheduling.md) for execution and scheduling.

### v28 cache and viewport

The standalone `single_benchmark` builds 100,000 plain panels, alternates a helper between two positions and checks the mesh against both serial references. Each timing below is the median of 30 warm evaluations. The working set is the Windows process peak observed during the entire benchmark, including references and transient allocations. It is separate from the panel allowance. The Max tests ran separately.

| Measurement | v27 MSVC | v28 MSVC | v28 GCC |
| --- | ---: | ---: | ---: |
| Process peak working set | 330.4 MiB | 316.0 MiB | 314.1 MiB |
| Warm build | 66.8 ms | 66.0 ms | 45.7 ms |
| Detailed viewport planning | 16.2 ms | 15.3 ms | 9.3 ms |
| Helper edit, 128 MiB cache | 31.4 ms | 28.8 ms | 21.6 ms |
| Helper edit, 16 MiB cache | 116.0 ms | 105.1 ms | 66.8 ms |
| Reused field samples, 16 MiB | 17,070 | 16,914 | 16,635 |

The comparison used a separate build of v27 commit `2d07cc9` and the same Visual Studio 2022 preset. With a 16 MiB cache, the last retained slot reached 98,733 on MSVC and 98,728 on GCC. These are one-based positions in layout order. The cache contains gaps. The additional size metadata costs space per panel, so the same allowance can hold slightly fewer pieces. Releasing job storage before allocating the full output reduced process peak memory in this comparison.

In `execution_benchmark`, the coordinator requested cancellation after 100 reused curved panels. Returning the cancellation error took 1.83 ms on MSVC and 1.82 ms on GCC. This single observation includes cleanup after the poll. It excludes the wait until the coordinator first sees a key press. It gives no upper bound for a large individual panel.

Nitrous now defers wire handle generation until after visibility tests and draw consolidation. The detailed planner skips grouping if the minimum placement cost already exceeds the budget. Individual wire handles, GPU buffers and full host meshes have separate lifetimes.

The scripted full Max 2027.1 comparison times three sequences of 12 camera moves per display mode. Each move includes redraw and message processing. The table shows the median total per sequence on the same 100,000-panel scene. Mode 4 ran first in each session.

| Run | Nitrous detail | Native full display | Local edit |
| --- | ---: | ---: | ---: |
| Before the final job storage change | 104 ms | 97 ms | 67 ms |
| Final build | 399 ms | 382 ms | 74 ms |

Both modes varied substantially between sessions. Native display was faster within each pair. The measurements do not show an end-to-end redraw improvement or isolate the source of the session variance. The final edit reused 99,976 panels, 382 pages, 799,808 converted vertices and 1,199,712 faces. The test matched every vertex and triangle index against a cache-disabled rebuild and checked conversion limits across six modifiers.

### v29 cache and viewport

**Repeated edits.** The `sustained_benchmark` fixture changes the height of alternating rows for 120 edits, then switches to the other rows for 120 more. Each generated mesh must match a fresh serial build. The fixture increases the cache allowance at the switch and finally disables caching to verify eviction. The baseline uses v28 commit `f56fc3c` built with the same MSVC preset and the new workload, omitting only the assertion that reuse must increase.

| Final edit of each phase | v28 MSVC hits | v29 MSVC hits | v29 GCC hits |
| --- | ---: | ---: | ---: |
| First row set, 128 KiB | 63 | 125 | 123 |
| Other row set, 192 KiB | 100 | 200 | 197 |

An exact hit now has priority over a recently changed panel. If the set of changing panels reverses, reuse can temporarily drop. In the MSVC run the first edit after the switch reused two pieces. Selection recovered as new hits accumulated. These are counts of reused pieces on a 960-panel layout.

**Large layouts.** In the separate 100,000-panel MSVC benchmark the 16 MiB helper edit took 106.0 ms in v28 and 106.8 ms in v29, measured as medians over 30 warm edits. Observed peak process working sets were 314.8 and 316.9 MiB. The improved reuse on alternating rows did not translate into a general speed or memory improvement on this workload.

**Viewport.** The automated test moves the camera 12 times per sequence. Each block contains three sequences. The test records the elapsed time around movement, complete redraw and message processing. Median and 95th percentile below cover 36 individual frames per block. The test runs detail, native, native, detail on one modifier with 100,000 panels. The reference workstation used an RTX 5070 Ti with driver 617.42.

| Display order | Session 1 median / p95 (ms) | Session 2 median / p95 (ms) |
| --- | ---: | ---: |
| Nitrous detail | 30.61 / 32.72 | 9.05 / 10.46 |
| Native | 30.27 / 32.68 | 8.80 / 9.87 |
| Native | 30.42 / 32.04 | 8.42 / 9.85 |
| Nitrous detail | 30.50 / 31.93 | 8.56 / 9.89 |

Both modes varied together across sessions. Reversing the order did not explain the difference. These wall-clock times include host work and cannot isolate GPU execution. The local edit took 74 and 71 ms respectively. Both runs reused 99,976 panels and 382 assembly pages, and matched every position and triangle index in a cache-disabled rebuild.

On the 960-panel two-material fixture, the two equal-size groups shared one sequential index buffer. The counters recorded nine writes and one hit. Updating one UV channel then replaced just that channel in each group. The test also checks the rendered checker against a native reference, detail budget fallback and cache rebuilding. Driver residency and release timing remain unmeasured.

### v30 mixed panel pressure

The standalone test moves a pivot across a 16 × 10 pattern. Each cell pairs a rounded panel with a custom tetrahedron. It uses UV channels 1 and 4 and explicit normals. Every 24 edits the allowance cycles through 256 KiB for eight edits, 512 KiB for eight, 128 KiB for seven and zero for one. At zero the test requires an empty cache and no hits. At every step the retained estimate must fit the allowance. Mesh, edge visibility, normals, smoothing and surface attributes must equal a fresh serial result.

Over 1,200 edits, MSVC recorded 51,530 cumulative hits on the v29 generator and 110,677 on v30. The baseline used the same fixture without the v30 minimum hit target. More hits can still leave costly pieces to regenerate. See [ADR 034](decisions/034-mixed-memory.md) for the tradeoff.

The [pressure script](../scripts/test-pressure.ps1) sampled each standalone process through 500 eviction cycles. Figures are in MiB. Private bytes are snapshots at the indicated edits. Peak working set includes the serial reference build.

| Compiler | Hits over 12,000 edits | Private at 1,200 | Private at 6,000 | Private at 12,000 | Peak working set |
| --- | ---: | ---: | ---: | ---: | ---: |
| MSVC | 1,107,166 | 12.71 | 13.85 | 13.79 | 16.09 |
| GCC | 1,003,194 | 11.43 | 12.34 | 12.14 | 14.73 |

Both processes finished below their midpoint private memory samples. These measurements cover this workload only. They cannot rule out leaks or establish Max or GPU memory limits.

### v30 camera timing

Two separate 3ds Max 2027.1 processes ran the same 100,000-panel scene. Each block measured 36 camera moves. Detail displayed 100,000 instances in 32 chunks. Native displayed the same 1.2 million triangles. Values are milliseconds, with medians calculated independently for each phase and for whole frames.

| Session | Display order | Move | Redraw | Posted messages | Frame median | Frame p95 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | Detail | 0.20 | 1.52 | 29.72 | 31.47 | 32.37 |
| 1 | Native | 0.21 | 1.42 | 30.02 | 31.60 | 32.31 |
| 1 | Native | 0.21 | 1.51 | 29.81 | 31.63 | 32.93 |
| 1 | Detail | 0.20 | 1.45 | 29.77 | 31.54 | 35.13 |
| 2 | Detail | 0.16 | 1.42 | 30.21 | 31.78 | 32.43 |
| 2 | Native | 0.16 | 1.47 | 30.02 | 31.63 | 33.84 |
| 2 | Native | 0.17 | 1.44 | 30.07 | 31.73 | 33.63 |
| 2 | Detail | 0.16 | 1.43 | 30.10 | 31.71 | 32.78 |

Most elapsed time fell inside `windows.processPostedMessages()` after `completeRedraw()`. That call can include deferred work and waits. The timings do not establish GPU execution cost or a speed advantage for either mode. Compare with the [v29 session variation](#v29-cache-and-viewport) before generalizing to other systems.

The local edits took 71 and 68 ms. Both reused 99,976 panels, changed 192 vertices and matched cache-disabled rebuilds. Both sessions passed image, buffer reuse and pressure checks. Three conversion caches were retained and three bypassed under the shared limit.

### v31 shading and redraws

The standalone shading benchmark uses a 160 × 160 grid of quads, split into 51,200 triangles with alternating slopes. Each of 21 passes builds adjacency, smoothing groups and explicit normals. The test checks every corner against the expected slope outside the timed interval. Median time on MSVC fell from 75.30 ms with the v30 generator to 29.92 ms with v31. Two further v31 runs measured 30.48 and 30.56 ms. This measures shading alone. Scene evaluation, mesh conversion and rendering are separate.

A 128-face fan exercises the full temporary buffer. A 129-face fan must return the work-limit error. The test also interrupts each of three shading phases and requires a cancellation error. A checkpoint interval bounds work in loop iterations. It does not guarantee a response time in milliseconds.

The separate curved sweep benchmark observed 1.60 ms on MSVC and 1.76 ms on GCC between detecting cancellation and returning to the caller. These figures exclude time waiting for the next poll. Both 12,000-edit runs matched the v30 hit counts. Peak standalone working sets were 16.28 MiB on MSVC and 14.92 MiB on GCC. These runs overlapped Batch regression tests, so they are functional stress checks.

In two full Max 2027.1 runs, the script changed seven progressive modifiers three times each, then deleted one source before refinement. Each run recorded seven automatic requests and one explicit plug-in redraw. The six remaining meshes matched uncached positions and triangle indices at their latest thicknesses. An initial assertion expected exactly six requests and failed. Deleting a node does not prove its modifier has been destroyed. The test now checks that the node is invalid, permits six or seven requests and requires at least one shared redraw.

The 100,000-panel fixture reused 99,976 panels in each session. Local edits took 73 and 69 ms and matched full rebuilds. Each moving block and the final stationary block measured 36 frames. Values below are medians in milliseconds. The first four columns report complete moving frames. The last two report separate phases for the stationary control.

| Session | Detail | Native | Native | Detail | Stationary redraw | Stationary messages |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 30.25 | 30.47 | 30.22 | 9.77 | 2.37 | 5.49 |
| 2 | 8.52 | 8.38 | 8.58 | 8.97 | 2.42 | 5.82 |

In session one, frame time dropped during the last moving block, before the camera stopped. The posted-message phase varied most. The moving redraw medians stayed between 1.39 and 1.50 ms. The stationary control ran last, so these results cannot isolate the cost of motion or establish a GPU speedup.

### v32 regression checks

The full Max 2027.1 run measured a 70 ms local edit on one modifier with 100,000 panels and 1.2 million triangles. It reused 99,976 panels. All vertex positions and triangle indices matched the uncached rebuild. The progressive burst grouped seven automatic requests into one explicit redraw. In detail, native, native and detail order the median moving frame times were 8.21, 8.70, 9.04 and 8.63 ms. These are observations from one session. See [v31](#v31-shading-and-redraws) for the variation within and across sessions.

MSVC and GCC each completed all eight standalone benchmarks and 12,000 mixed-pattern edits. Each compiler passed 30 repetitions of six suites covering execution, sustained edits, pressure, shading, viewport preparation and [closed-path seam changes](paths.md). The [real editor probe](max2027.md#placement-and-layer-editor-automation) checks repeated changes separately inside Max.

### v33 regression checks

A local edit on the 100,000-panel Max 2027.1 fixture took 69 ms and reused 99,976 panels. The full set of positions and triangle indices matched an uncached build. Median moving frames measured 8.33, 8.24, 8.12 and 8.30 ms in detail, native, native and detail order. Seven progressive requests shared one explicit redraw. These figures cover one session with plain panels. They do not estimate the cost of a folded or heavily trimmed surface.

The standalone builds passed all eight benchmark modes, 12,000 mixed-pattern edits each and 30 repetitions per compiler of seven stress suites. The new continuity tests cover stepped thresholds, wrapped profiles, overlapping unfolded islands, fold offsets and UV parity. Max Batch regenerated the wrapped door fixture with 98,824 triangles after reload and verified the two rendered images matched.

### v34 regression checks

Both full Max 2027.1 sessions used one modifier with 100,000 plain panels and 1.2 million triangles. Each local edit reused 99,976 panels and matched the uncached geometry. These timings use the default layout with panel checks off. Enabling explicit conflict checks forces full evaluation, including in the viewport.

| Session | Edit | Detail | Native | Native | Detail |
| --- | --- | --- | --- | --- | --- |
| v34 first | 73 ms | 30.24 ms | 30.46 ms | 30.42 ms | 30.39 ms |
| v34 repeat | 71 ms | 30.38 ms | 30.57 ms | 30.36 ms | 30.30 ms |
| v33 rerun | 73 ms | 30.31 ms | 30.42 ms | 30.23 ms | 30.30 ms |

The last four columns are moving-frame medians in test order. The previous v33 session measured about 8 ms. Repeating the test with the retained v33 modules immediately after the v34 sessions reproduced the slower frame times in both modes. The cause of the change between sessions remains open. These runs do not establish a viewport speedup.

MSVC and GCC each completed eight standalone benchmarks, 12,000 mixed-pattern edits and 30 repeats each of eight targeted suites. See the [verification table](roadmap.md#verification).

### v35 paired redraws

Run `./scripts/test-nitrous.ps1` with an active hardware viewport. On the single modifier with 100,000 panels, the script measures 24 pairs per display mode. Each pair includes one camera change and one stationary redraw. The order alternates between pairs. Both steps call `completeRedraw()` and `windows.processPostedMessages()`. The log records each phase and the combined time. Movement includes setting the camera position. Read the `Paired sample` lines in the run’s `result.txt` for individual measurements.

MSVC and GCC each passed all eight standalone benchmarks and 12,000 mixed-pattern edits. Two separate full Max editor sessions each applied 60 consecutive layer changes and checked conflict handling. The following viewport runs started after the CPU and Batch suites finished. Panel inspection was off. Explicit triangle checks run synchronously and have their own work limit.

| Run and mode | Moving redraw | Moving messages | Moving total | Stationary total |
| --- | ---: | ---: | ---: | ---: |
| 1 · Full | 1.53 ms | 28.92 ms | 30.50 ms | 45.80 ms |
| 1 · Nitrous detail | 1.51 ms | 28.78 ms | 30.28 ms | 45.51 ms |
| 2 · Full | 1.48 ms | 29.02 ms | 30.59 ms | 45.51 ms |
| 2 · Nitrous detail | 1.58 ms | 28.43 ms | 30.25 ms | 45.45 ms |

Each column reports its own median. The two local edits took 74 and 73 ms. Each reused 99,976 panels and matched the full rebuild. Stationary redraws alone took 15.10–15.18 ms. Both modes spent most moving-frame time inside message processing. That interval can include waits and other host work. These observations do not isolate a GPU bottleneck or explain the faster historical sessions. Capture host and presentation traces before changing viewport defaults.

### v36 collision checks

Run `pattern_tests collision_benchmark` on a standalone build. The first case places 8,192 isolated triangles in one panel and compares the same self-check with index storage disabled and enabled. This sparse arrangement is favorable to spatial pruning. The index used 832 KiB of array storage. Dense intersections and nested surfaces can cost substantially more.

The second case generates 100,000 panels with 5 mm joints. The first scan checks 2 mm clearance. Moving four columns by 6 mm then creates four penetrating pairs in each of 250 rows. The second scan checks penetration with zero clearance. Both scans use the modifier’s 32 million work limit and exclude generation time. Each panel has twelve faces, below the index threshold. The timings measure the panel sweep, self-checks and triangle tests for this layout.

Medians of three standalone runs per compiler, alternating MSVC and GCC on the reference workstation after the Batch suite finished.

| Build | 8,192 faces direct | 8,192 faces indexed | 100,000 clear panels | 100,000 panels with 1,000 conflicts |
| --- | ---: | ---: | ---: | ---: |
| MSVC RelWithDebInfo | 697.35 ms | 2.01 ms | 1,721 ms | 1,799 ms |
| GCC RelWithDebInfo | 134.76 ms | 1.28 ms | 418 ms | 425 ms |

All runs found exactly the expected pairs with no self-intersection flags. The large difference between standalone builds merits profiling the small-panel path in the MSVC build used by Max. These figures exclude viewport conversion, rendering and scene evaluation.

### v36 desktop timing

Run `./scripts/test-nitrous.ps1 -Composition` to start the camera test and a separate observer. The observer reads Windows desktop composition counters until the test process exits. It writes `composition.csv` to the run directory. The runner matches performance-counter timestamps to the first and last of the 96 [paired samples](#v35-paired-redraws). Run without the switch to omit the observer. Editor automation runs separately.

The refresh interval comes from the desktop timing report. These counters describe the whole desktop. They cannot measure Max frame delivery or distinguish a driver wait from other work inside the message loop.

Both full Max 2027.1 sessions sampled 100,000 plain panels with inspection off. Local edits took 75 and 72 ms, reused 99,976 panels and matched the uncached geometry. Both sessions reported a desktop refresh interval of 16.67 ms and 251 desktop samples over about 3.81 seconds. The table shows independent medians in milliseconds for 24 pairs per mode.

| Run and mode | Moving redraw | Moving messages | Moving total | Stationary total |
| --- | ---: | ---: | ---: | ---: |
| 1 · Full | 1.55 | 28.65 | 30.28 | 45.24 |
| 1 · Nitrous detail | 1.61 | 28.82 | 30.40 | 45.49 |
| 2 · Full | 1.57 | 28.41 | 30.15 | 45.54 |
| 2 · Nitrous detail | 1.61 | 28.54 | 30.43 | 45.62 |

The message call again accounted for most moving-frame time in both modes. A per-process trace is still needed to identify the cause. The composition counters advanced once per observer sample in these runs, so their deltas cannot establish the application’s presentation rate.

### v37 collision checks

Run `pattern_tests collision_benchmark` on both standalone builds. The first two 100,000-panel cases repeat the [v36 fixture](#v36-collision-checks). The indexed triangle test remains separate. The box layout benefits from verifying that each panel has six complete axis-aligned sides. Curved surfaces and most transformed custom meshes still need triangle tests.

For the incremental case, retain the original clear layout, shift four columns and check again at the original 2 mm clearance. The sweep still visits all panel bounds. Exactly 99,000 panels matched the previous clear snapshot. The changed layout produced 1,000 pairs. A separate scan shrinks and moves every tenth box into its neighbor. The surfaces never cross and containment accounts for all 10,000 pairs. Timings exclude generation, copying the initial snapshot and host conversion.

Median milliseconds from three alternating standalone runs per compiler after Batch exited, both RelWithDebInfo.

| Build | 100,000 clear | 1,000 penetrating pairs | Incremental, 2 mm | 10,000 nested boxes |
| --- | ---: | ---: | ---: | ---: |
| MSVC | 41.27 | 74.23 | 46.29 | 80.74 |
| GCC | 36.38 | 44.99 | 41.47 | 48.35 |

The equivalent MSVC clear and penetration cases took 1,721 and 1,799 ms in v36. The incremental case uses a different clearance from the penetration case, so the difference between those columns cannot isolate the effect of caching. In the separate 8,192-triangle fixture MSVC took 696.69 ms for a direct scan and 2.03 ms with the spatial index. GCC took 132.16 and 1.33 ms respectively.

### v37 process timing

The full Max observer samples CPU time consumed by all threads of the launched process over the interval covered by the paired camera test. Compare it with elapsed time only as a measure of aggregate CPU activity. This does not identify which thread waited or establish GPU presentation latency.

One early automated session produced a Python thread warning while other workloads were active. It reached the Nitrous success marker and exited normally. The cause was not isolated.

Two subsequent standalone Max sessions passed without that warning. Both verified 80 reused inspection results before running the camera suite. On the 100,000-panel scene with inspection off, local edits took 73 and 72 ms and reused 99,976 panels. Both meshes matched the fresh rebuild. The paired tests recorded 703 ms of total process CPU time in each window of about 3.8 seconds. Moving frame medians across Full and Nitrous detail ranged from 30.05 to 30.38 ms, including 28.40 to 28.79 ms in message processing.

The optional `-Presentation` run returned Windows access denied (5) for the temporary process-filtered DXGI session. No presentation events were captured. The other run used `-Composition` alone. Actual present-call duration, driver waits and the cause of the message-phase delay remain unverified.
