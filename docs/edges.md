# Edge finishing

[Visual guide](README.md) · [UVs and materials](surfaces.md) · [Draft previews](#draft-previews)

In **Tecton Floor → Edge finishing → Edit edges and normals**, try Round with a 2 mm radius, four segments and smoothing at 35°. The diagram magnifies the requested cross section. Finish underside too mirrors the profile along the lower rim.

| MAXScript property | Default | Meaning |
| --- | ---: | --- |
| edgeProfile | 0 | 0 sharp, 1 equal-width 45° chamfer, 2 bevel with independent depth, 3 quarter-round |
| edgeWidthMM | 2 | Width across the cap or round radius, 0.01–10,000 mm |
| edgeDepthMM | 1 | Bevel drop, 0.01–10,000 mm |
| edgeSegments | 4 | Round segments, 2–16 |
| edgeBottom | false | Also finish the underside |
| smoothEdges | false | Write smoothing groups |
| explicitNormals | false | Write angle-weighted normals at each face corner |
| creaseAngle | 35 | Maximum angle between faces for blending, 0–180 degrees |
| normalBias | 0 | Blend toward the geometric face normal, 0–100% |

Sharp leaves geometry unchanged. The other modes finish the upper perimeter, including holes and cuts. Vertical corners stay mitered. Generated rims share the panel material and continue the cap UV chart down the profile when projection preserves winding. Walls have a separate chart. Oblique projections can stretch or require extra seams. Captured mesh elements retain their topology. Requested shading also applies to them.

The generator reduces the profile to fit thin panels and short cuts. A pinched outline or a tilted solid trimmed to variable height can retain sharp edges. The preview reports affected counts. With clipping before layers, transforms can stretch a finished profile. More segments increase triangle and memory costs.

![Scanline render of eighty rounded panels with two checker materials](images/edges.png)

## Draft previews

Repeat, layers and edge finishing share a top and 3D view. Gold traces the original outline and holes at the base plane. The view fits all generated geometry including overhangs. Change an offset or toggle final clipping and watch the silhouettes and counts. Use OK to apply or Cancel to discard.

The preview uses the last evaluated shape and settings for that modifier, including the last instance evaluated. Evaluate again after changing the input. Without a snapshot it labels a sample layout with an opening. Scene sources need a valid evaluation. Input selection and image reads run on the host thread. During rapid edits, [adaptive previews](inspection.md) show wireframes before the detailed result. Use Manual to pause updates. A 16 MiB generator budget, 100,000 triangle ceiling and drawing work limit keep the preview bounded. A preview limit does not disable valid settings.

This is a geometry preview with illustrative lighting. It shows explicit normals, uses flat shading otherwise and omits materials and UVs. Verify final shading in the renderer.
