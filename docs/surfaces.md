# UV and materials

[Visual guide](README.md) · [Edge finishing](edges.md) · [Mesh variants](motifs.md#mesh-variants-and-materials)

Open **Tecton Floor → UV and materials → Edit UV and materials**. The four tabs configure independent UV channels. The table selects a material once for each generated panel. Settings belong to the modifier and are embedded in the scene.

![Teal and orange checker textures with seeded rotation, scale and offset on 80 panels](images/surface.png)

This [Max Batch scene](../tests/max2027/surface.ms) uses a 76 mm repeat, up to 45° of turn, 18% scale variation and offsets up to one repeat. Material weights of 3 and 1 produced 58 teal panels and 22 orange panels with surface seed 71.

## Choose a projection

| Projection | Behavior |
| --- | --- |
| Off | Keep a captured map if present. Leave generated panels unmapped on this channel. |
| Continuous box | Anchor the texture to the local surface origin. Keep random ranges at zero for continuous grain across coplanar faces. |
| Panel box | Center the coordinates on the original panel base and align U to its first edge after transforms. Cut fragments retain that origin. |

Box projection uses the dominant face normal to select one of six signed directions. Caps and sides have separate texture vertices. Adjacent triangles on the same chart share vertices. Coordinates may extend beyond 0–1. Use a tiling texture. Oblique faces can show projection distortion and charts may overlap. This workflow does not produce a unique lightmap atlas.

**Physical repeat.** Width and height specify the local millimetres covered by one texture repeat on the projection plane. A 600 × 300 mm rectangle mapped with 200 × 150 mm repeats spans three repeats horizontally and two vertically at zero rotation. Different Max system units preserve the repeat. Scaling the object above the modifier can stretch the result. Set bitmap tiling to 1 and disable additional real-world scaling in the shader when the generator controls the physical size.

**Variation.** The coordinate rotation is applied before division by width and height. Offset adds whole or fractional repeats. Random ranges are symmetric around the base values. A scale range of 20% changes physical repeat sizes by a factor between 0.8 and 1.2 on both axes. Each channel samples its own shifts, angle and scale. The surface seed controls these samples and the material draw without changing the layout or mesh variant. All pieces of the same cut panel share its sample.

## Assign materials

1. Assign a Multi/Sub-Object material to the target node. Match its IDs to the IDs in the editor. Shaders and assets stay in Max.
2. Enable **Weighted material IDs**. Enter up to 16 IDs and relative integer weights. Zero skips a row. At least one row needs a positive weight.
3. Check the chance column. For example, weights 3, 1 and 0 mean 75%, 25% and 0%. Repeated IDs combine their probabilities. These are probabilities, so a finite layout can differ from the percentages.
4. Captured face IDs take priority unless **Replace captured face IDs** and weighting are both enabled. Captured UVs take priority unless **Replace captured UVs on enabled channels** is checked. An inactive channel always retains its captured data. Missing maps can be generated without replacing authored channels.

With all options off, generated panels use Max material ID 1. If only some faces have UVs, the other faces use a shared zero coordinate on that channel. The [motif format](motifs.md) stores original maps and IDs independently of these scene overrides.

## MAXScript

The example uses a selected node with Tecton Floor at the top of its stack. Channel 1 forms a continuous 500 × 250 mm texture. Channel 2 varies per panel. The material table uses two entries on a fresh modifier.

~~~maxscript
(
    local p = $.modifiers[1]
    undo "Set panel surfaces" on (
        p.uvMode[1] = 1
        p.uvWidthMM[1] = 500
        p.uvHeightMM[1] = 250
        p.uvMode[2] = 2
        p.uvOffset[2] = [0,0,45]
        p.uvJitter[2] = [1,1,18]
        p.surfaceSeed = 71
        p.materialIDs[1] = 1
        p.materialIDs[2] = 2
        p.materialWeights[1] = 3
        p.materialWeights[2] = 1
        p.weightedIDs = true
    )
)
~~~

| Parameter | Values |
| --- | --- |
| uvMode[1–4] | 0 off, 1 continuous, 2 panel |
| uvWidthMM, uvHeightMM | Four values each, 0.1–1,000,000 mm, default 1,000 |
| uvAngle | Four rotations in degrees, −360 to 360 |
| uvOffset | Four triples with U and V offsets within ±10,000 repeats and random rotation range 0–360° |
| uvJitter | Four triples with U and V random ranges from 0 to 10,000 repeats and scale range 0–95% |
| surfaceSeed | 0–1,000,000 |
| materialIDs, materialWeights | 16 one-based IDs from 1 to 65,535 and weights from 0 to 10,000 |
| weightedIDs, replaceIDs, replaceUV | Boolean switches, initially false |

Invalid settings preserve the input shape and report −17 in lastEvaluation. Mapping consumes the same geometry output budget as the panel mesh. Reduce enabled channels or candidate count if the budget is exceeded. See [ADR 014](decisions/014-surfaces.md).
