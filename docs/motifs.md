# Design a repeating motif

A motif is one repeated cell. Its pitch sets the distance to the next cell along the surface U and V axes. Each element has its own size, angle, elevation and optional mesh.

![Nine cells of the relief preset rendered in Max, each with a panel and a four-sided pyramid](images/motif.png)

The [relief example](../presets/relief.tecton.json) repeats a 300 × 200 mm cell over a 900 × 600 mm rectangle. Each cell has a 20 mm panel and a 60 mm pyramid raised 5 mm. The [ashlar example](../presets/ashlar.tecton.json) mixes four blocks with seeded variation.

## Author a pattern

1. Apply [Tecton Floor](floor.md) to a closed planar spline. Click **Panel Pattern → Motif designer**. The first draft uses the current rectangular dimensions and gap. **Load preset** opens an existing `.tecton.json` in the draft.
2. Set **Cell U** and **V**. The dashed rectangle shows one cell. The preview shows neighboring cells and the current seed before scene rotation, repeats and layers. It is a plan view, so elevation changes can be invisible.
3. Add, duplicate, disable or remove elements. **Base center** measures U and V from the lower left of the cell and N from the surface. The rotation turns around that center. Elements can cross cell edges and overlap. Spacing comes from positions, pitch and sizes. The standard width, depth, thickness and gap controls are inactive while using the motif.
4. Set **Max reduction** independently per axis. For example, 25% on a 200 mm width gives widths from 150 to 200 mm. Dimensions have a 0.1 mm floor before scene effects. Change the distribution seed to resample. Cell coordinates, stable element IDs and seed determine the result. Changes to sibling elements leave existing samples intact.
5. **Save preset** writes the draft immediately. **Use motif** applies the design to the scene. Cancel discards scene edits and leaves any explicitly saved file intact. Choosing a built-in pattern keeps the last applied motif available in the designer. Loading another preset replaces the draft.
6. Apply [repeats](floor.md#repeat-and-clipping) to cells and [layers](distribution-design.md) to individual elements. Origin, plane, angle, seed, minimum cut, repeats, clipping, density, height effects and layers belong to the modifier. Reusing the file in another scene can give a different result with different settings.

## Capture geometry

Choose a scene node and **Capture mesh** to replace the selected panel with a static triangle snapshot at the current time. Use geometry with nonzero object-space X and Y extents. Bake node transforms into the mesh first if they should affect its orientation. Each bounding-box axis is independently fitted to the element size. A flat XY source stays flat. Capture again to update it, or use **Convert to panel** to discard the snapshot.

The file contains geometry and edge visibility. It omits node links, animation, UVs, material IDs, custom normals, smoothing groups, shader graphs and texture files. Check redistribution rights before sharing a preset. Validation checks triangle structure and indices. It does not repair nonmanifold or self-intersecting geometry.

Panels are cut to the spline. Mesh elements are placed whole if their projected bounding box fits, including around holes. This can omit a narrow or concave shape that would otherwise fit. By default the test precedes layer transforms, so moved elements can overhang. Enable **Clip after layer transforms** to test the posed box instead. Minimum cut checks both projected base edge lengths for meshes.

## File and scene contract

Version 1 uses UTF-8 JSON with a maximum size of 2 MiB. See [ADR 012](decisions/012-motifs.md) and the examples. Up to 32 elements can share a budget of 8,192 vertices and 16,384 triangles. Pattern ID 20 reads the embedded motifData string.
