# ![TECTON KIT — Open geometry. Endless possibilities.](docs/images/tecton-kit.svg)

<p align="center">
  <strong>Procedural panel modeling for Autodesk 3ds Max</strong><br>
  <a href="#get-started">Get started</a> ·
  <a href="docs/README.md">Visual guide</a> ·
  <a href="presets">Presets</a> ·
  <a href="docs/roadmap.md">Roadmap</a> ·
  <a href="CHANGELOG.md">What's new</a> ·
  <a href="https://mohsenicreative.com/">mohsenicreative.com</a> ·
  <a href="https://mohsenicreative.com/links">Contact</a>
</p>

[![CPU regression](https://github.com/mohsenicreative/TECTON-KIT/actions/workflows/core.yml/badge.svg?branch=main)](https://github.com/mohsenicreative/TECTON-KIT/actions/workflows/core.yml) · [Release checklist](docs/release-readiness.md)

Draw a room outline, follow a curved wall or select faces on a roof. **Tecton Pattern** turns that surface into individual panels with editable joints, cuts and finishes. Move a spline knot or change the panel width and the layout rebuilds with it.

| [Curved cladding](docs/paths.md) | [Roof panels](docs/direct.md) | [Custom relief](docs/motifs.md) |
| :---: | :---: | :---: |
| [![Rigid panels following a circular wall around a window](docs/images/bending.png)](docs/paths.md) | [![Rows of panels crossing the ridge of a pitched roof](docs/images/direct.png)](docs/direct.md) | [![Teal and amber pyramid tiles with weighted mesh variants](docs/images/variants.png)](docs/motifs.md#mesh-variants-and-materials) |
| Bend panels or keep them flat. | Trim to selected faces. | Mix your own meshes. |

> [!IMPORTANT]
> **Source-only development preview · v43** · The native plug-ins target **3ds Max 2027 on Windows x64**. There is no installer or compiled release yet. Build from source and work in a copy of your scene.

**New in v43** · [Align a pattern across adjacent surfaces](docs/pattern.md#edit-several-objects), preview the selection together and choose which settings to copy. [Link influence layers](docs/pattern.md#share-influence-layers) for live updates or [save a layout](docs/pattern.md#reuse-a-layout) for another scene.

[![Layout Studio in 3ds Max with a 30 degree rotation and two origin offsets](docs/images/studio.png)](docs/pattern.md#layout-studio)

## Design a layout

Choose from **20 built-in patterns** or draw a repeating cell in the [Pattern Editor](docs/motifs.md). A pattern sets the starting arrangement. Repeats, openings and influence layers control how it changes across the surface.

[![Twenty layouts rendered in 3ds Max, including running bonds, basket weaves, herringbone, chevron and hexagons](docs/images/patterns.png)](docs/pattern.md#pattern-reference)

*Generated with Tecton Pattern and rendered in 3ds Max. [Compare the patterns](docs/pattern.md#pattern-reference) · [Reproduce the gallery](docs/pattern.md#verification)*

| Design task | Controls |
| --- | --- |
| **Set the rhythm** | [Repeat and clipping controls](docs/pattern.md#repeat-and-clipping) shift rows, columns or diagonals along three axes. Repeat up to 16 steps, skip selected steps or fit whole rows. |
| **Leave room for openings** | [Doors, windows and spline cutouts](docs/openings.md) keep openings clear on flat and curved surfaces. Adjust perimeter and reveal clearances separately. |
| **Vary the relief** | [Influence Layers](docs/distribution-design.md) use helpers, splines, bitmaps or cameras to control panel size, rotation, position and presence. [Heatmaps](docs/inspection.md) show each layer’s reach. |
| **Finish the panels** | [Bevel or round the edges](docs/edges.md), set physical texture scale on four UV channels and [mix material IDs by weight](docs/surfaces.md). |
| **Edit a dense scene** | Use [Progressive](docs/README.md#edit-a-dense-layout) for a quick sample while editing. Switch to Nitrous for camera navigation or Full before exporting. |

## Get started

### Build the 3ds Max plug-ins

Follow the [Windows setup guide](docs/compatibility.md) for the matching Max SDK, MSVC toolset, Windows SDK and Qt kit. From the repository root in PowerShell, build the modules and launch a separate Max session using the workspace plug-ins.

```powershell
.\scripts\build-max2027.cmd
.\scripts\start-max2027.ps1
```

The launcher uses a project-local plug-in configuration. Other custom plug-ins may be absent from that session. For an existing session, see the [session loader and troubleshooting guide](docs/max2027.md).

### Choose your starting geometry

| Start with | Use | Example |
| --- | --- | --- |
| A closed spline | Tecton Pattern → Placement → Fill Outline | [Tile a room around a column](docs/pattern.md) |
| A planar path | Tecton Pattern → Placement → Follow Path | [Wrap a curved wall](docs/paths.md) |
| A mesh or selected faces | Tecton Pattern → Cover Mesh Faces | [Clad a roof](docs/direct.md) |
| An outline and a separate mesh | Tecton Pattern → Placement → Project onto Mesh | [Project across two slopes](docs/conformance.md) |
| An empty scene | Create → Geometry → TECTON KIT → Tecton Panel Grid | [Build a rectangular array](docs/max2027.md#try-it) |

### Make your first panel layout

1. In Top view, draw a **Rectangle** measuring 3,000 × 2,000 mm and apply **Tecton Pattern** from the modifier list.
2. Open **Pattern & Size → Built-in Patterns**. Double-click **Half bond**. Set Width to 500 mm and Depth to 250 mm. Under **Layout & Joints**, set Joint to 5 mm.
3. Change the rectangle’s dimensions below the modifier. The joints stay staggered while the perimeter panels update to fit.

Try the [curved wall walkthrough](docs/paths.md#first-layout) next, or [load a relief preset](docs/README.md#try-a-preset) to build your own repeating pattern.

<details>
<summary><strong>Build the standalone C++20 geometry libraries</strong></summary>

The CPU libraries use only the C++ standard library. With CMake 3.27 or newer, Ninja and a configured C++20 compiler, run the following from the repository root.

```sh
cmake --preset ninja
cmake --build --preset ninja
ctest --preset ninja
```

For Visual Studio 2022 on Windows, run `./scripts/test-vs2022.ps1` in PowerShell 7. See [development and verification](docs/development.md) for other configurations.

</details>

## Working at scale

**Background inspection** · [Run collision checks in the background](docs/inspection.md#check-in-the-background) while you edit. Red outlines show faces involved in a conflict. Amber crosses [mark folds with thickness errors](docs/direct.md#check-thickness-at-folds).

| Workload | What the tests verified |
| --- | --- |
| Wrapped door · 3ds Max 2027.1 | A door crossed the seam of a circular wall, survived scene reload and produced identical draft and full renders. |
| Folded sheet · standalone CPU | A 125 mm panel followed a ridge at 37.5 mm with zero subdivisions. The test checked texture interpolation, material IDs and closed edges. |
| [Collision scan](docs/performance.md#v37-collision-checks) · standalone CPU | MSVC checked 100,000 clear panels in 41 ms and found 1,000 overlapping pairs in 74 ms. Separate tests verified incremental reuse and 10,000 nested boxes. |
| Cutout clearance · standalone CPU | A panel inside a cutout passed at 3 mm clearance and was flagged at 3.01 mm. |
| Joint clearance · Max Batch | A 21 mm clearance flagged 20 mm joints. Optional cleanup kept eight of 16 panels. |
| [Layer editor](docs/max2027.md#placement-and-layer-editor-automation) · 3ds Max 2027.1 | Two runs of 60 successive edits protected scene values after Undo and timeline changes. |
| Closed wall · standalone CPU | Across 54 seam edits, both directions and all three bend modes matched fresh builds, including mapped surfaces and explicit normals. |
| [Explicit normals](docs/performance.md#v31-shading-and-redraws) · standalone CPU | On 51,200 corrugated triangles, median shading time fell from 75.3 to 29.9–30.6 ms in the MSVC test. |
| Progressive edits · 3ds Max 2027.1 | Seven automatic refinement requests shared one plug-in redraw in each of two sessions. All six surviving layouts matched uncached geometry after a deletion. |
| Repeated edits · standalone CPU | Across 1,200 edits to a mixed pattern, the v30 cache reused 110,677 pieces in total, up from 51,530 in v29 on the same MSVC fixture. Each edit matched a fresh build. |
| Curved cladding · standalone CPU | Moving a helper rebuilt 18 of 1,380 panels in each of three bend modes. The results matched fresh builds. |
| Textured wall · 3ds Max 2027.1 | Reusing 126 panels preserved vertex positions, face indices, material IDs and UV indices on channels 1 and 4. |
| 100,000 plain panels · 3ds Max 2027.1 | Two runs rebuilt 24 panels on one modifier in 73 and 72 ms. Moving frames took about 30 ms. All positions and triangle indices matched a full rebuild. |

The CPU generates the mesh. Nitrous uses the GPU for viewport display. Cache capacity and layout complexity affect how much work an edit can reuse.

[Choose a viewport mode](docs/README.md#edit-a-dense-layout) · [See benchmark conditions](docs/performance.md#v30-mixed-panel-pressure) · [Compare frame timings](docs/performance.md#v37-process-timing) · [Review test coverage](docs/roadmap.md#verification)

## Project and community

Created by **Mohammadreza Mohseni** · [mohsenicreative.com](https://mohsenicreative.com/) · [Contact and social links](https://mohsenicreative.com/links) · [GitHub](https://github.com/mohsenicreative)

The first release will focus on procedural modeling without local intelligence or model dependencies. [Next on the roadmap](docs/roadmap.md#next-work-in-order) are complex surfaces, longer editing sessions and installation testing.

For bugs and feature requests, [open a GitHub issue](https://github.com/mohsenicreative/TECTON-KIT/issues). For a geometry issue, include the pattern, dimensions, system units and a minimal example without client data.

[Contributing](CONTRIBUTING.md) · [Architecture](docs/architecture.md) · [Roadmap](docs/roadmap.md) · [Development history](CHANGELOG.md)

## License and attribution

Copyright 2026 **Mohammadreza Mohseni**. TECTON KIT is distributed under the [Apache License 2.0](LICENSE). Commercial use and redistribution are welcome. When redistributing the software, include the license, mark modified files prominently and preserve applicable credit and notices under Section 4 and [NOTICE](NOTICE). Your renders and artwork require no attribution.

The native integration uses [Qt 6.8.3](https://doc.qt.io/qt-6.8/licensing.html) by The Qt Company and contributors, the [Autodesk 3ds Max SDK](https://aps.autodesk.com/developer/overview/3ds-max-api) and the [Microsoft Windows SDK](https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/). These dependencies are supplied separately under their own terms. See [third-party notices](THIRD_PARTY_NOTICES.md).
