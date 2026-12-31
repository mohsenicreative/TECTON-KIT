# ADR 022 · Parallel panel generation and explicit instances

Accepted for the v18 development build.

## Context

Panel clipping, edge profiles, shading and UV generation are independent once placement is known. The modifier has a single evaluated output. Creating or editing scene nodes during ordinary evaluation would introduce side effects and make undo, rendering and repeated evaluation unsafe.

## Decision

An optional Execution attached to Inspection supplies the worker limit, cancellation, cache snapshot and counters. Keep the standard-library reference path for callers without an execution context. Use the existing serial rectangular fast path where applicable. Keep Max SDK calls, Qt, scene reads, field sampling and job enumeration on the caller. Workers consume immutable domain data, claim batches of eight indices and own their output slots. A failed thread launch can reduce concurrency. Join all workers before returning, check work and payload limits including hits, then concatenate in original candidate order and restore face ranges. The stop token is shared. Only the caller polls the host.

Compare the full relevant domain, masks, joints, motif, seed, clipping, edge and surface options before considering a cached slot. Require exact agreement on the candidate geometry, key, evaluated frame, anchor, height and motif element. A change to one distribution row can preserve unaffected results. Changing enumeration order can reduce reuse. Publish immutable snapshots of completed stages. Projection preparation, distance sampling and panel construction have independent caches. A failed evaluation cannot publish partial output geometry.

The Max adapter stores v18 settings in the parameter block. Counters, cached pieces, BVH data and preview timers are transient. Render and explicit baking request full geometry. A separate command creates native nodes in one undo transaction. The core compares translated geometry and attributes exactly after hash bucketing. The original source remains editable.

## Consequences

Parallel results and hit paths must match serial mesh order and attributes. Temporary pieces and the merged result can coexist in memory. The configured retention limit estimates panel storage only. The caller still performs final merge, surface deformation and host conversion. Viewport proxies are simplified modifier output, so downstream consumers can see them. Instance baking creates a static snapshot and can create unique objects where attributes differ. See [usage and measurements](../performance.md).
