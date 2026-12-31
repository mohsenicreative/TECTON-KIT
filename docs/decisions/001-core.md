# ADR 001 • Own the CPU mesh and test it offline

Accepted for the foundation.

We need executable geometry tests before host dependencies are available. Use two C++20 static libraries, contiguous indexed triangles, doubles for positions and an explicit payload ceiling. CTest drives a small executable whose checks survive release builds. A panel grid exercises placement, extrusion, indexing and budgets without committing to polygon algorithms.

Host-native meshes would tie testing to one ABI. A general half-edge mesh would add storage before we need adjacency. The trade-off is explicit host conversion and limited topology queries. Revisit adjacency for bevels and editing. Evaluate pinned Clipper2, Earcut or alternatives against holes, winding, degeneracy and licensing before adoption. Revisit a test library when fixtures and diagnostics outgrow this harness.

Next [ADR 002](002-host.md).
