# ADR 023 · Shared CPU scheduling and progressive viewport evaluation

Accepted for development v19. Extends [ADR 022](022-execution.md).

## Context

A fixed limit of eight workers left time on the table on a 32-thread workstation. Creating a fresh team for every edit also incurs repeated startup and teardown. Blocking a viewport on all clipped and finished panels makes large layouts harder to adjust. Only Max can safely manage scene objects and modifier invalidation.

## Decision

Use one lazy C++20 worker pool per linked generator module. Tecton Pattern and its linked Qt editors share that pool. The caller reserves a slot and publishes a ticket for helpers. Each ticket refers to the current evaluation only until all its participants finish. Workers claim batches of eight candidates. Output assembly remains in candidate order. Waiting callers poll cancellation outside the scheduling mutex. A failed thread launch reduces the number of participants. The Max module drains the pool in LibShutdown. Standalone callers can shut it down explicitly and subsequent calls fall back to serial generation.

Auto sets a ceiling of one fewer than the runtime logical CPU count with a minimum of one. A positive custom count cannot exceed that ceiling. Maximum Performance overrides custom limits and allows all logical processors. A modifier-owned transient accessor keeps that exception local to the current session. A save-first warning remains visible beside the checkbox. No process affinity or OS priority settings change.

Use one participant for fewer than 128 pending jobs, then cap assignments at one participant per 16 pending jobs. Apply an additional estimate for captured geometry, using four times the largest mesh payload against 128 MiB of concurrent scratch. This is a scheduling heuristic. It does not bound total process memory. Count shared reservations before assigning helpers.

The v19 parameter block appends the Maximum flag, widens the worker setting and adds viewport quality 3. Progressive evaluation takes evenly spaced candidates in stable order and emits a complete sample mesh. Eligible polygon pieces, including unchanged cached pieces omitted from the sample, remain available for the full pass. The serial rectangular path samples tiles. Host-side changes advance a revision. A 350 ms Qt timer resolves an animatable handle, verifies the revision and requests a redraw on the host thread. A stale timer cannot publish geometry. Rendering, baking and off-UI evaluations bypass the sample. Manual refinement uses the same revision check.

## Consequences

The pool never reads scene objects or UI state. No detached work can outlive a modifier evaluation. Both passes run synchronously when Max evaluates them. Candidate enumeration, field reads, final merge, conformance, bending and mesh conversion can still dominate latency. Regular sample spacing can alias a repeating pattern. Progressive mode is opt-in because intermediate output can be consumed by operations higher in the modifier stack. Use Full for export, collapse and modeling. See the [performance guide](../performance.md).
