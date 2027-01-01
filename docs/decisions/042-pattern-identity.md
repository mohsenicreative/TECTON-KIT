# ADR 042 • Give the modifier and grid distinct identities

Accepted for v38. Supersedes the pre-release naming constraints in ADRs 004–006.

## Context

The modifier accepts a planar outline, a path, direct mesh input or a spline with a separate projection target. The independent rectangular grid object has six parameters. Artists need to distinguish these tools before creating geometry.

## Decision

Keep TECTON KIT as the suite. Use Tecton Pattern and Tecton Panel Grid in Max, with spaces removed for the [constructors and module stems](../max2027.md#native-names). Rename the C++ entry points to generate_pattern and generate_panel_grid. PatternGeometry describes the generated result. PanelPattern describes its inputs.

Expose the three spline workflows as a single choice. Clear the incompatible flag before enabling another mode and group both writes in one undo operation. Mesh input takes precedence over stored spline choices during evaluation. Preserve those choices for a later switch back to a spline. Keep these decisions in the adapter. The same physical dimension is labeled Height on a path and Depth on an outline.

The pre-release rename adds no aliases. Class IDs and stored parameter types do not require changes for a display and constructor rename. Builds with the same class IDs cannot coexist in a session. Existing scripts must use the new names. Earlier scenes have no compatibility guarantee.

## Verification

Check both constructors and module filenames in the loader, run the standalone and host suites and exercise the real Placement controls with the isolated editor probe. Inspect the command panel and editor labels at multiple display scales before release.
