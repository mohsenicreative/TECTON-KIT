# ADR 034 · Mixed panel sizes and verification boundaries

Accepted for development v30. Extends [ADR 033](033-edit-history.md).

## Context

Selecting solely by edit history and layout order can spend much of a limited cache on a few large pieces. Meanwhile, earlier shutdown flags could not distinguish MAXScript teardown from plug-in cleanup. Camera measurements included redraw and message processing in a single number.

## Decision

Use the existing per-piece storage estimate, including local maps and shading attributes. If the full set does not fit and the largest piece costs at least twice the smallest, let pieces costing up to 1.5 times the minimum compete for up to half of the remaining allowance. Then let all unretained pieces compete for the balance. Both passes prefer exact hits, rotate across ranges and check cancellation. Preserve the previous policy for uniform costs, complete caches and sampled previews. Keep mesh assembly in candidate order.

Use additional Max notifications only in instrumented Batch sessions. Record MAXScript shutdown and the broadcast before plug-in shutdown as separate observations. Never call script code from these callbacks. Record elapsed time for camera motion, complete redraw and posted messages independently. These timings measure host calls and include synchronization.

Keep AddressSanitizer in standalone builds. Public CI checks the tracked source inputs and builds the CPU targets without proprietary SDKs. Host tests and their raw reports remain local.

## Consequences

A higher panel hit count can leave expensive panels to rebuild. The policy does not promise a lower frame time or a smaller process working set. Changing storage estimates or the allocator can change hit counts without changing the geometry. The [pressure fixture](../performance.md#v30-mixed-panel-pressure) compares generated results to serial ones and exercises full eviction.

A fresh profile can still load installed packages. The [host evidence](../max2027.md#trace-module-shutdown) and the [release checklist](../release-readiness.md) distinguish a test run on a developer workstation from clean-machine validation.
