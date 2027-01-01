# 040 · Bounded triangle indexing and fold diagnostics

Accepted for v36. Extends [ADR 039](039-finite-folds.md).

## Decision

Keep the stable panel sweep and the existing survivor order. For each precise comparison, index the larger face range when it contains at least 32 triangles and the two arrays fit the scratch allowance. Use axis-aligned triangle bounds, longest-axis median splits and leaves of up to eight entries. Query with the clearance margin and skip duplicate self-pairs. Both paths call the same narrow phase. No host objects enter the index.

Reuse scratch capacity within the scan and release it on return. The default 16 MiB allowance covers the index arrays only. A smaller allowance selects direct bounds comparisons. A zero allowance is the reference path in tests. Work exhaustion, allocation failure during analysis or cancellation marks a scan incomplete. Check cancellation during bounds collection, index construction, traversal, the panel sweep and the read-only phase of compaction. Finish an in-place compaction once mutation starts.

For faces on one panel, require positive interval overlap along the six in-plane edge normals to distinguish coplanar overlap from a shared boundary. For nonparallel faces crossing along the same chord, intersect both triangles with the opposite plane and compare the resulting intervals. Retain strict piercing, distance and containment checks. Floating-point tolerances still apply. Containment can require quadratic work, and the per-comparison index is rebuilt for repeated neighbors.

Record the number of final folded vertices, fallback vertices and maximum absolute plane residual. Use the incident normals retained by the bounded solver. Exclude adaptive probes and discarded panels. The adapter exposes transient diagnostics. Saved settings remain unchanged.

## Measurement

The optional Windows test observer samples desktop composition using a process handle limited to synchronization. It runs outside Max, writes only to its test directory and exits with the test process or after three minutes. Match the desktop performance counter to the camera test timestamps. Desktop counters do not identify individual Max GPU submissions.

See [inspection](../inspection.md#check-finished-panels), [corner diagnostics](../direct.md#check-thickness-at-folds) and [measurements](../performance.md#v36-collision-checks).
