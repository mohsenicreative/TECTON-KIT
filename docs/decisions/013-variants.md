# ADR 013 · Mesh variants and surface preservation

Accepted for v9. Extends [ADR 012](012-motifs.md).

## Decision

Keep pattern ID 20 and parameter 53. Decode version 1 mesh elements as a single choice of weight 100. Write version 2 documents with an ordered choices array. An element shares placement, transforms and envelope across choices. Use a separate deterministic sample of the element address and scene seed for a relative integer weight. No global random state or mutable draw sequence is required.

Store face material IDs and channel‑1 texture vertices with independent indices. UV seams can split a shared geometric vertex and UV triangles may collapse. Geometry validation alone cannot validate map faces. Check array sizes, finite coordinates, indices and aggregate budgets before publication. Carry sparse ranges in PatternGeometry so stock panel layouts avoid per-face mapping allocations.

Keep geometry capture on the Max thread. Both the dialog and the TectonMotifs.capture function-published method call the same snapshot implementation. Share only plain owned data with the generator. Keep shaders, textures and assignments to nodes under scene control. This avoids asset-path dependencies and preserves a portable file, at the cost of requiring matching material slots on the target.

The visual library reads a bounded folder on demand, skips unsupported documents and revalidates the selected file on acceptance. The designer edits an isolated draft. No persistent index, network service or installation step is required.
