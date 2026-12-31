# ADR 003 • Measure before adding a compute backend

Accepted for the foundation.

The grid has a predictable output size and very little arithmetic per vertex. GPU transfers and host conversion may dominate. Keep a serial CPU reference and deterministic indexing. Defer a scheduler, oneTBB, Vulkan, CUDA and D3D12 linkage until a measured bottleneck justifies one.

Evaluate D3D12 first for vendor coverage on Windows. Compare a CUDA specialization only where end-to-end gains cover another toolchain. Require identical indices and attributes, documented numerical tolerances and CPU replay on recoverable failures. Keep drivers and runtimes optional. A capability probe is not performance evidence.
