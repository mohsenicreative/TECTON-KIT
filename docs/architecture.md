# Architecture

## Implemented data flow

Grid and pattern tests or optional Max modules → tecton_generators → tecton_core → C++ standard library. The two libraries are static. Headers live under include/tectonkit. The separate Windows inventory tool is outside this graph.

A caller supplies a PanelGrid value and an optional byte budget to generate_panel_grid. The generator checks dimensions, multiplies 32-bit counts in 64 bits, checks index capacity, extents, payload and container limits, reserves both vectors, emits faces in fixed order and checks the result. A variant contains an owned Mesh or PanelGridError. There is no shared state, scene access or partial output.

## Product boundaries

[Tecton Pattern](pattern.md#command-panel) is a modifier over spline or mesh input. [Tecton Panel Grid](max2027.md#try-it) constructs an independent object. The Max adapter owns the distinction between input detection, displayed placement and stored controls. The generator receives resolved layout options. See [ADR 042](decisions/042-pattern-identity.md).

### Visual feedback

Native placement cards draw into the control rectangle on the UI thread. They share the Qt diagram renderer with the path editor. Dialog styles are local to each editor. The built-in browser snapshots scalar values at launch and uses the generator’s polygon layout visitor to draw bounded samples. Neither filters nor zoom create scene parameters. The full evaluated Max object remains the reference for cuts, surface fitting and transforms.

[ADR 043](decisions/043-draft-preview.md) covers modeless editor synchronization and the temporary viewport overlay. The Qt preview sends borrowed geometry to a synchronous callback. Only copied, bounded line segments survive the call. The modeless session checks its target again before committing.

[ADR 044](decisions/044-viewport-authoring.md) describes the active viewport tool and the bounded target snapshot. Input changes the dialog draft. The Max adapter draws the handle and wire layers independently. Both the thumbnail and wire preview use the CPU conformance path on eligible mesh targets.

[ADR 045](decisions/045-selection-and-handles.md) covers the captured layout group, working planes and heatmap sampling. The Max adapter validates and deduplicates modifier identities. The Qt editor controls the scope.

[ADR 046](decisions/046-pattern-management.md) describes portable layout files, one-hop influence links, bounded viewport previews and the transform used to align coplanar outlines. The scene owns links. The standalone generator receives resolved values.

## Planar patterns

The [pattern modifier](pattern.md) projects straight shape loops into local U/V coordinates and preserves elevation along the normal. [ADR 006](decisions/006-patterns.md) describes the pattern controls and extension path. The planar core validates simple rings and selects the legacy cell path or the [general polygon path](decisions/009-polygon.md). The adapter snapshots scene references and bitmap luminance for the distribution layer stack. The [distribution stage](decisions/007-distribution.md) selects a row shift, occupancy and thickness by signed lattice key. The generator clips retained candidates to the outline and holes, filters cuts and extrudes exposed surfaces. The adapter checks host precision and publishes one native mesh or retains the input shape. [ADR 005](decisions/005-pattern.md) records the supported domain, module boundaries and persistence contract.

## Tecton Panel Grid

| Field | Default | Accepted range |
| --- | ---: | --- |
| columns, rows | 1 each | Positive uint32, subject to limits below |
| width_mm, depth_mm | 600, 300 | Each finite, 0.001 through 100,000,000 mm |
| thickness_mm, gap_mm | 20, 3 | Same positive range |
| payload_budget (execution option) | 64 MiB | size_t bytes for vertex and triangle data |

Positions are local, right-handed double precision millimetres. The first lower corner is (0,0,0). Columns advance along +X, rows along +Y, thickness along +Z. Pitch is dimension plus gap. No outer border. A positive gap keeps neighbouring solids separate. Each XY extent must be at most 100,000,000 mm. These provisional bounds keep increments representable in double. Recheck after conversion to host precision.

Each panel contributes eight vertices and twelve outward-facing triangles, counterclockwise from outside. Indices are zero-based uint32. Columns vary fastest. At most 2^29 panels are indexable. The tighter payload limit uses panel_bytes (336 on tested builds), excluding allocator overhead, copies and future host buffers. Keep the default unless a caller has an explicit memory plan.

PanelGridError distinguishes invalid_input, index_limit, extent_limit, budget, allocation and invalid_mesh. valid_triangles rejects empty triangle lists, nonfinite vertices, out-of-range indices and zero or nonfinite cross products. Exact zero suffices for these bounded boxes. Arbitrary polygon input needs separate robust predicates and a scale-aware tolerance policy. The validator does not test intersections, closedness or orientation. Tests separately check edge pairing and outward normals on a fixture.

PanelGrid remains an in-memory contract. The optional [Max 2027 adapter](max2027.md) persists its six inputs in parameter block v1, converts physical lengths to system units and fills the SimpleObject2 triangle mesh on host evaluation. See [ADR 004](decisions/004-panel-grid-object.md) for IDs and limits. It uses smoothing group 0 and one default face material ID. Grid has no UVs or material assets.

The [distribution layers](distribution-design.md) separate candidate generation, weight sources, selection policies and per-axis transformations. [ADR 010](decisions/010-layers.md) defines the v6 stack. It snapshots 3D sources, selects panels by stable key and by default poses each retained solid after clipping and extrusion. [ADR 011](decisions/011-repeat.md) adds signed procedural repeats before layer sampling and optional clipping of posed prisms against vertical boundary walls.

## Host, worker and GPU responsibilities

| Component | Responsibilities |
| --- | --- |
| Max adapter | Tecton Panel Grid is an independent object. Tecton Pattern is a modifier for shape and mesh inputs. The adapter reads scene references, transforms, units and parameter blocks on host threads. It checks host precision and publishes a complete Max mesh. |
| CPU generators | Own clipping, topology, placement and final attributes. Workers process copied inputs. The host checks revision, input and target data before accepting a background result. See [spatial refinement](decisions/029-spatial-refinement.md). |
| Nitrous display | Chooses a display representation per view and reuses geometry and buffers. Camera movement leaves the evaluated mesh intact. [Viewport modes](performance.md#viewport-detail) explain which other modes can change downstream geometry. |

[ADR 039](decisions/039-finite-folds.md) limits cuts to finite shared segments and fits multi-plane offsets. Explicit conflict checks refine sweep candidates using finished triangles and solid-angle containment. Interactive preview guides retain the envelope method. The Max adapter exposes the self-intersection count without adding a saved parameter.

[ADR 040](decisions/040-collision-index.md) adds a bounded triangle hierarchy to explicit checks and reports the worst fold residual through the projection result. Desktop timing uses a separate test executable. The native modules do not link to the observer.

[ADR 041](decisions/041-background-inspection.md) defines when a previously clear panel can be reused and how the host publishes a completed collision check. The same coordinator handles refinement and inspection. Removal remains synchronous.

## Future boundaries

- **Optional compute.** Evaluate Direct3D 12 and CUDA only on measured workloads. Include upload, execution and readback costs. Require CPU parity, bounded memory, cancellation and recovery on device failure. Keep device preferences out of geometry data.
- **Local intelligence.** Deferred beyond the first release. If introduced, isolate inference in a separate process. Validate versioned requests and scene permissions, and require confirmation for consequential changes. Saved scenes must regenerate without inference.

See [core decision](decisions/001-core.md), [host decision](decisions/002-host.md) and [compute decision](decisions/003-compute.md).

## Authored patterns

[ADR 012](decisions/012-motifs.md) separates the owned C++ motif from Qt serialization and Max capture. The generator enumerates each element against its own candidate window, applies cell repeats, samples dimensions and hands the result to the polygon generator. Panels and captured triangles share selection, layer transforms and output budgets. Only panels are cut. [Preset contract and examples](motifs.md).

[ADR 013](decisions/013-variants.md) extends motifs with weighted choices and independent surface data. Every emitted mesh can carry a range of face IDs and channel‑1 map topology. The Max adapter resolves these ranges into output faces. The Qt library enumerates a bounded local folder and draws cards using the generator. No file scan occurs during modifier evaluation.

[ADR 014](decisions/014-surfaces.md) defines the shared surface pass. The orthogonal and polygon generators both send the final triangle range, original address and posed panel basis to the same CPU implementation. Surface ranges now support four independently indexed maps. The [surface guide](surfaces.md) documents projection, units, seeds and precedence.

[ADR 015](decisions/015-edges.md) adds constrained profile rings to the polygon extruder, then derives smoothing masks and per-corner normals from the final mesh. The Max adapter writes explicit normals and smoothing groups independently. The [draft previews](edges.md#draft-previews) reuse the CPU generator and draw a depth-buffered orthographic image in Qt. Layer rows are the only influence model in v11.

[ADR 016](decisions/016-inspection.md) describes the optional CPU inspection data, bounded distance reuse and transient viewport strokes. Spacing for independent rows lives in the same placement iterator used by final polygon generation. The [inspection guide](inspection.md) lists controls and limits.

[ADR 017](decisions/017-paths.md) adds an optional path stage to the panel generator. The Max adapter reads one spline as a planar polyline with bounded Bézier subdivision. The CPU stage develops a distance-by-height rectangle, uses existing placement and clipping, then splits and maps triangles to successive path sections. It interpolates map coordinates before deriving shading from the bent surface. See the [path workflow](paths.md).

[ADR 018](decisions/018-openings.md) defines opening geometry, reference handling, editor lifetime and draft viewport detail. [Architectural openings](openings.md) modify the flat domain before placement and the developed wall before the path sweep. The reference-free CPU layer stack can reuse validity across frames for local uniform, grid and seeded rows. World, image and scene-based layers keep time-specific evaluation.

[ADR 019](decisions/019-bending.md) extends the path stage with rigid tangent and flat chord placement. The route supplies merged corner joint intervals to final clipping. Each flat panel uses one frame per uninterrupted run. Flexible panels retain station subdivision. All modes share the developed placement, opening and influence pipeline.

[ADR 020](decisions/020-conformance.md) adds an optional [mesh projection](conformance.md) stage after planar generation. The adapter resolves a target node into a triangle and face-selection snapshot in local millimeters. The CPU generator indexes projected faces, places or refines panels, transfers UV and material attributes, then rebuilds shading and reports coverage. The spline sweep and mesh projection are separate placement modes.

[ADR 021](decisions/021-direct.md) extends Tecton Pattern to evaluated mesh input. Direct mode uses the incoming stack mesh and a projected boundary mask. Optional unfolding preserves surface distances on compatible sheets. The CPU preparation cache contains copied geometry, index and chart data. [Direct mesh layouts](direct.md) describes the two input workflows and diagnostics.

[ADR 022](decisions/022-execution.md) defines optional CPU execution, cancellation, ordered assembly and per-evaluation cache snapshots. Max owns viewport quality selection and explicit scene creation. The generator returns portable panel groups for [proxies and instance baking](performance.md).

[ADR 023](decisions/023-scheduling.md) introduces shared worker reservations and a persistent pool. A progressive viewport evaluation samples candidates before geometry construction and reuses matching panels when the latest revision refines. A timer on the host thread requests the complete pass. All-thread scheduling requires an explicit session opt-in.

[ADR 024](decisions/024-viewport.md) separates CPU refinement from view-dependent display. The core owns a bounded queue and checks refinement identity. The Max adapter owns scene invalidation, polling, mesh conversion and Nitrous resources. A camera switch changes render items while the evaluated Nitrous mesh remains complete.

[ADR 025](decisions/025-instancing.md) introduces stable spatial grouping and conservative bounds tests in the CPU library. The adapter retains immutable instance batches across edits and selects visible batches independently per view. Progressive evaluation also accepts copied layer and cutout inputs.

[ADR 026](decisions/026-detail.md) adds an intermediate triangle display level. The core groups exact translated copies and estimates buffer requirements. The Max adapter reads final corner normals and maps, builds instance data and retains native mesh display for unsupported materials or layouts.

[ADR 027](decisions/027-viewport-profiling.md) separates exact repeated meshes from packed material batches. GPU stream reuse and optional wire timestamp queries belong to the Max adapter. Profile generation, planning, conversion and view callbacks separately using the [performance guide](performance.md).

[ADR 028](decisions/028-incremental-conversion.md) preflights the CPU merge and keeps reusable Max conversion data in the adapter. Exact point and face checks allow localized edits while every evaluation still produces an independent mesh.

[ADR 029](decisions/029-spatial-refinement.md) adds spatial reuse for complete ordered layouts and CPU-only projection tickets. The Max adapter checks target identity by value before publication and accounts for conversion reservations across modifiers.

[ADR 030](decisions/030-partial-reuse.md) extends spatial reuse to partially retained layouts and bitmap changes. The CPU can reuse batches of assembled geometry and share the immutable projection index with a refinement ticket.

[ADR 031](decisions/031-curved-assembly.md) extends assembly reuse to finished geometry and caches bent panels by the identity of their flat source, route, bend mode and shading settings.

[ADR 032](decisions/032-retention-and-shutdown.md) distributes partial retention across the layout, defers per-chunk wire handles until visibility is known and drains CPU workers when Max begins shutdown.

[ADR 033](decisions/033-edit-history.md) explains how verified hits influence partial retention, how equal-size GPU groups share sequential indices and how Batch observes shutdown phases.

[ADR 034](decisions/034-mixed-memory.md) describes storage-aware partial caching, additional shutdown observations and standalone sanitizer coverage.

[ADR 035](decisions/035-interactive-shading.md) covers per-vertex normal reuse, cancellation inside panel tasks and coalescing automatic redraw requests on the Max application thread.

[ADR 036](decisions/036-layer-recovery.md) describes conflict detection in the layer editor, asset resolution and slot-specific feedback.

[ADR 037](decisions/037-continuity.md) describes how the developed domain handles periodic openings, overlapping triangles and shared offsets on folds.

[ADR 038](decisions/038-panel-precision.md) adds crease intersections before deformation. Final panel checks use the evaluated mesh and its probe ranges. The optional cleanup pass compacts the owned result before host conversion, leaving generation caches reusable.
