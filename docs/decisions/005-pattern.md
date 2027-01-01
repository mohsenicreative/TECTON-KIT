# ADR 005 • Clip a rectilinear floor before extrusion

Accepted for the first floor experiment.

A room outline is useful below a modifier because the artist can still edit its knots and transform. Use an object-space modifier in TectonPattern.dlm, alongside the existing TectonPanelGrid.dlo. Its class ID is (1525034328, 472489234), internal name TectonPattern. Reference 0 owns block 0 version 1. Parameter IDs 0 through 4 are widthMM, depthMM, thicknessMM, gapMM and stagger. Preserve IDs, class names and units across scene versions. The grid's saved schema is unchanged.

The reusable planar kernel accepts a limited class of polygons. Snap millimetres to tenths, validate rectilinearity, reject self-contact and classify one outer loop and its holes by containment. Subdivide on the sorted distinct knot coordinates. Membership is constant inside each resulting cell, so an even-odd test at the exact doubled midpoint suffices. Intersect tile extents only with the overlapping cell ranges. The generator emits two caps, shares indices inside the tile and emits walls only on the exposed boundary. This handles split remnants and holes even inside one tile. The result is repeatable, with extra coplanar triangles where boundary axes cut through tiles.

This approach uses only C++20 and has bounded work for the v1 input limits. It avoids repeated solid Boolean operations. It does not extend directly to diagonal edges or curves. Before expanding the domain, compare pinned polygon clipping and hole-aware triangulation libraries against the area, topology and invalid-input tests. Review licenses before adopting one. Keep this path as a reference for orthogonal cases.

The modifier reads host shape data and parameters during evaluation and publishes a complete TriObject only after conversion. Invalid input leaves the original shape in the stack. The CPU API distinguishes error types. A visible host diagnostic is deferred. No geometry is serialized in the parameter block and no GPU or UI dependency enters the core.
