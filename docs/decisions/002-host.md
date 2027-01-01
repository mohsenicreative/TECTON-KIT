# ADR 002 • Prove one host ABI first

Accepted for the initial Batch target. See [ADR 004](004-panel-grid-object.md) for the verified toolchain and object choice.

Target Max 2027 first because its [documented C++20 toolchain](../compatibility.md) aligns with the core. Build x64 with VS 2022 v143 and 19041. Keep release runtime and symbols for development, subject to sample property verification. Treat each Max year as a separate build and package until tested.

Supporting four hosts immediately multiplies sample, serialization and deployment checks. A newer compiler alone does not establish ABI compatibility. If the 2027 sample is unavailable, investigate 2026 independently before changing targets. Choose modifier versus object after a real input and stack experiment.

Next [ADR 003](003-compute.md).
