# TECTON KIT development history

## Unreleased

The first release will ship without local intelligence. Model integration is deferred until after the first release. The v-numbers below track development and scene parameter formats. No compiled release has been published.

| Stage | Changes |
| --- | --- |
| v43 | [Preview a selection and align coplanar outlines](docs/pattern.md#edit-several-objects). Copy selected layout settings, link live influence layers and exchange portable layout presets. |
| v42 | [Capture several layouts](docs/pattern.md#edit-several-objects) for one undoable edit. Layout rings follow mesh slopes and adapt to zoom. Add world-space influence controls, falloff rings and viewport heatmaps. |
| v41 | [Drag the pattern in the viewport](docs/pattern.md#edit-in-the-viewport), adjust grid periods and distance radii with handles, and preview direct mesh coverage or a separate projection target. |
| v40 | [Layout Studio](docs/pattern.md#layout-studio) adds drag, rotation, snapping and one-step undo. Preview sampled wires on spline layouts and reload stale editor drafts before applying. |
| v39 | Illustrate placement modes, bends and corners. Filter built-in patterns by family, switch to compact cards and zoom into a sample based on modifier settings. Keep the first layer inspector visible when starting with an empty stack. |
| v38 | Rename the modifier to Tecton Pattern and the object to Tecton Panel Grid. Start with input-aware placement, separate diagnostics and output, and unify the editor names. Script constructors and native module filenames change. |
| v37 | Reuse collision checks, scan in the background, accelerate box and containment tests, outline conflict faces and mark fold errors. Add process timing to the camera harness. |
| v36 | Index dense triangle sets, detect coplanar self-overlaps and matching intersection chords, report fold accuracy, extend cancellation checks and correlate camera tests with desktop composition timing. |
| v35 | Stop crease cuts at shared endpoints, fit complex corners, test triangle clearance and containment, flag self-intersections and pair moving and stationary viewport samples. |
| v34 | Split deformable panels at unfolded creases, interpolate UVs and fit three-plane corners. Inspect finished panels for clearance and minimum volume, with optional removal. |
| v33 | Wrap openings across closed-wall joints, place doors on stepped thresholds, unfold vertical sheets, miter sampled creases and report conflicting source triangles. |
| v32 | Detect layer conflicts after Undo and timeline changes, reload stale drafts, identify missing source slots and keep layer controls reachable on smaller displays. Added animated instance, bitmap recovery and closed-curve tests. |
| v31 | Reuse weighted corner normals, check cancellation within complex panels and share automatic redraws across progressive modifiers. Added dense shading, edit burst and stationary camera tests. |
| v30 | Mixed-size panel caching, extended pressure tests, split redraw timings, shutdown diagnostics, standalone AddressSanitizer and public CPU regression checks. |
| v29 | History-aware partial cache retention, shared index buffers, per-frame camera profiling, sustained editing tests and Batch shutdown tracing. |
| v28 | Regional panel retention, earlier release of temporary geometry, cancellation checks inside sweeps, deferred wire handles and earlier worker shutdown in Max. Added a native-only Batch control. |
| v27 | Reuse of assembled geometry for mapped and beveled panels, local field updates along unwrapped paths and caching of swept panels. Fixed a mesh conversion failure at coincident spline and projection boundaries in inch units. |
| v26 | Incremental bitmap sampling, partial-cache spatial edits, reusable mesh assembly pages and shared background projection indices |
| v25 | Spatial reuse for helper and spline edits, background mesh projection, adaptive panel retention and a shared conversion cache allowance |
| v24 | Higher layout limits, preallocated CPU assembly, incremental Max vertex and face conversion and a verified 100,000-panel single-modifier fixture |
| v23 | Viewport profiling, shared mesh streams, consolidated wire draws, per-panel material and UV batches and 100,000-panel scene tests |
| v22 | Detailed Nitrous instances, UV and material-aware grouping, three camera ranges and a per-layout GPU detail budget |
| v21 | Adaptive camera thresholds, spatially grouped GPU instances, frustum culling, partial GPU updates and background refinement for layers and spline cuts |
| v20 | Camera-dependent Nitrous wire previews and optional background refinement for progressive layouts |
| v19 | Shared CPU workers, adaptive scheduling, session-only Maximum Performance and progressive viewport sampling |
| v18 | Parallel panel generation, incremental caching, cancellation, proxies and native instance baking |
| v16–v17 | Mesh projection, selected faces, direct mesh input, exact layout boundaries, unfolding and adaptive refinement |
| v13–v15 | Spline-following layouts, architectural openings, rigid and flexible bends and corner joints |
| v10–v12 | Procedural UVs, weighted materials, edge finishing, smoothing, normals, heatmaps and spacing diagnostics |
| v7–v9 | Repeating offsets, user-defined motifs, visual presets and weighted mesh variants |
| v4–v6 | Influence fields, rotated polygon clipping and distribution layers |
| v1–v3 | Native panels, spline boundaries, holes, layout controls and selectable patterns |
| Foundation | Portable C++20 geometry, automated tests and native 3ds Max 2027 integration |

See the [roadmap](docs/roadmap.md) for verification results and remaining work.
