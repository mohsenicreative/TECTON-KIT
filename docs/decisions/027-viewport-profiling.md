# ADR 027 · Attribute batching, stream reuse and profiling

Accepted for development v23. Extends [ADR 026](026-detail.md).

## Context

Repeated panel extraction remapped and hashed each panel even when its vertex order and attributes matched the previous one. One UV edit could also rebuild unrelated hardware buffers. Per-instance UV overrides in the installed Max SDK assign a constant coordinate across the entire instance, which loses texture gradients. The SDK example for Multi/Sub-Object resolves zero-based material IDs through the material itself.

## Decision

Keep CPU generation authoritative. For adjacent copies with matching face counts, verify connectivity by index displacement, relative corner positions, edge visibility, normals, smoothing and surface data. Reuse the previous prototype only on an exact match. Other panels still follow canonical remapping and equality checks.

Use translated GPU instances for identical data. When attribute diversity prevents sharing, pack complete triangles in source order by material ID. Start another group when adding a panel would exceed 8,192 triangles. Never split a panel for this rule. Enforce the existing placement, group, triangle and memory limits. Resolve supported Multi/Sub-Object children through GetSubMtl and convert them with the SDK material helper. Link the adapter against MaxGraphicsObjects. A missing or nested child, mixed IDs within a panel or a failed preparation selects native geometry.

Keep a single previous set of vertex streams and sequential index buffers per modifier. Match by batch slot, semantic, byte length and exact content. Replace changed streams and preserve old handles for any existing display items. Recreate transforms when rebuilding the group. Camera-only updates can reuse the entire detailed set. A smaller detail estimate can retire old data early. Clear or replace the cache when leaving Nitrous or explicitly clearing caches.

Retain spatial wire batches for frustum rejection and partial updates. When the entire set is visible, a combined batch can replace many render items. Skip the extra upload during a localized update.

Time generation, conversion, planning and SDK callbacks with a monotonic host clock. Optional wire timestamp queries are nonblocking. Skip a sample while an earlier result is pending. Keep raw hardware ticks separate from calibrated host intervals. Render item counts measure submissions. Drivers may issue a different number of hardware draws.

## Consequences

Packing preserves per-panel mapping but can increase buffer size. The adapter retains CPU vertex copies for exact comparisons. This optimization does not incrementally patch Max mesh topology. Max still receives a complete mesh. The [profiling guide](../performance.md#profiling-a-layout) explains the measurements and limits. More work remains on hardware timing calibration, device loss, mixed submaterials and workloads with little repetition.
