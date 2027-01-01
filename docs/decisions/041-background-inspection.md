# 041 · Incremental panel checks and asynchronous publication

Accepted for v37. Extends [ADR 040](040-collision-index.md).

## Correctness and cost

A box qualifies for the fast path only if its nonzero extents and twelve triangles describe six complete axis-aligned sides. Each side must consist of complementary corner triangles. Skip the self-crossing loop for these boxes and use strict coordinate tests for their interiors. General shells retain the signed solid-angle test with an early bounds rejection. The panel sweep uses squared box distance to reject diagonal gaps. The most recently built triangle index can serve another comparison against the same range in this scan.

Only complete, non-removing checks supply reusable results. For an unchanged clearance, compare the previous probe in the same slot, its face range, indices and referenced positions exactly. Previously clear panels can skip their self-test. A pair can skip the narrow phase only if both panels passed those checks. Recompute volume thresholds and the spatial sweep. Reuse does not infer equivalence from a node name or hash. Index shifts, previously flagged panels and changed geometry are safe misses.

## Host ownership

The optional check uses a copied mesh, probe ranges, guides and scalar settings. The snapshot payload must fit the smaller of the configured panel budget and 64 MiB. A previous snapshot and a new job may coexist. The bound excludes allocator overhead and temporary index storage. No Max references or polling callbacks travel to the CPU queue. The caller retains the generated result for immediate conversion.

Use the existing bounded refinement queue and its worker shutdown path. A main-thread timer resolves the modifier handle, verifies the active ticket and consumes a completed result once, checking revision, owner and time. Replacement or deletion cancels the ticket. Removal, rendering, baking, insufficient snapshot capacity and queue refusal use synchronous evaluation. Cache clearing discards the retained frame.

## Diagnostics

Emit a bounded set of witness triangles and fold positions. They are transient, isolated from final geometry and share the display budget. A containment witness need not be an intersection curve. An incomplete check cannot authorize removal.

The optional timing observer reads process CPU totals. The separate presentation option requests a temporary DXGI trace filtered to the launched process, saving timestamps, event IDs and thread numbers only. Lack of access leaves presentation timing unavailable. Never change trace membership or permissions from the runner.
