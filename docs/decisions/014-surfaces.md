# ADR 014 · UV generation and material assignment

Accepted for v10.

## Decision

Finalize surface data once per retained candidate after clipping and pose evaluation. Preserve the existing orthogonal and polygon geometry paths. Each supplies its stable panel key, first face and vertex indices, center and tangent basis. The optional source supplies captured maps and face IDs. Keep this pass in the CPU generator so Max only needs to translate indexed arrays.

Project onto signed box faces in the surface frame or a panel frame. Construct an orthonormal panel basis from the transformed first edge and plane normal to preserve physical spacing under layer scale. Each candidate uses one transform per channel, including disconnected cuts. Reuse a texture vertex for each geometric vertex and chart pair. This avoids seams at internal triangulation edges while allowing independent coordinates at box edges. Account for map faces, map points and material IDs in the output budget. Reject invalid options before generation.

Use the surface seed and placement address for an integer cumulative material draw and independent per-channel transforms. No dependence on traversal order, material selection for another panel or mutable random state. Keep geometry selection and variant sampling separate.

## Persistence and compatibility

Append parameters 54–65 to the Max parameter block. Defaults generate no channels or IDs. Captured assignments win unless explicitly overridden. Keep the existing channel‑1 field in the preset codec. Only additional captured channels require format 3. Geometry templates stay portable and scene materials remain on the target node.

## Trade-offs

Four channels and sixteen material rows bound the interface and memory cost. Dominant-axis projection can stretch oblique faces and overlap charts. The design supports repeating textures, with no automatic unique atlas or shader creation. See [settings and examples](../surfaces.md).
