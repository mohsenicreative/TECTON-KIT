# Contributing to TECTON KIT

For a geometry bug, include the pattern, dimensions in millimetres, seed, plane and the smallest set of boundary points that reproduces it. For host issues, add the 3ds Max build, system units and steps to reproduce in a new scene. Remove private paths and client data. Please discuss changes to file formats or persistent parameter IDs in an issue first.

## Preparing a change

1. Branch from `main`. Keep each commit focused and describe the behavior it changes.
2. Keep the C++20 libraries independent of Autodesk, Qt and GPU runtimes. Use the repository clang-format configuration.
3. Add regression coverage. For geometry changes, check winding, area or volume, determinism, invalid inputs and resource limits where applicable.
4. Run the [CPU tests](docs/development.md). For native changes, run the [Max build and Batch checks](docs/max2027.md) where available. Report which configurations you tested.
5. Update the relevant guide. Record changes to architectural boundaries or scene compatibility in [an architecture decision](docs/decisions/).

Keep generated files under `out/` and local reports under `.local/`. Do not submit SDK files, vendor samples, compiled modules, personal credentials or proprietary scenes.

## Licensing

Contributions are accepted under the [Apache License 2.0](LICENSE). Retain applicable attribution and copyright notices. Use accurate SPDX copyright information for new files. Document the source and license of any third-party material before introducing it.
