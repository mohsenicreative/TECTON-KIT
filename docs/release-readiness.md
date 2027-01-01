# First release checklist

TECTON KIT remains a source-only development preview. This checklist tracks evidence for a future release. No installer or compiled plug-in is distributed. Local intelligence remains outside the first release.

## Automated checks

| Check | How to reproduce | Evidence to retain |
| --- | --- | --- |
| Public inputs | Run `python scripts/check-source.py` from a clean checkout | Source revision, version consistency, attribution and documentation targets |
| CPU regression | Run the [standalone builds](development.md#cpu-builds) and review the [CPU workflow](../.github/workflows/core.yml) | Successful tests on each supported compiler |
| Memory safety | Run `scripts/test-asan.cmd` with the MSVC AddressSanitizer component installed | CTest result and any sanitizer diagnostics |
| Repeated edits | Run `pwsh -NoProfile -File scripts/test-pressure.ps1` after the VS build | The local CSV covers 500 cache evictions in one process |
| Host behavior | Run the [Max Batch suite](max2027.md) and compare native and registered controls | Listener checks, process exit and lifecycle events for each stage |
| Layer editing | Run the [isolated editor probe](max2027.md#placement-and-layer-editor-automation) | Apply, Undo, conflict handling, Reload and process exit |
| Graphics | Run `scripts/test-nitrous.ps1` on a dedicated desktop session | Image parity, simultaneous edits, deleted pending sources, stationary and moving frame timings and cache pressure results |

Keep private host logs, scenes, SDK files and generated binaries out of Git. A nonzero process exit counts as a failure even after a successful listener check.

## Open release work

- Reproduce the shutdown tests on a clean 3ds Max 2027 installation. Record the installed application packages, system units, host build, GPU and driver. Resolve or characterize any remaining exit exceptions.
- Verify normal editing, undo, missing references, high DPI and repeated scene resets. Check the visual appearance of materials and UVs on additional GPUs and multiple views.
- Review the supported host and runtime matrix, applicable redistribution terms, the Apache license, NOTICE, original attribution and third-party notices.
- Verify installation, update and removal in a disposable environment. Check module version metadata, symbols and signing. Obtain owner approval before publishing any compiled artifact.

See the [current verification record](roadmap.md#verification) for pass counts and limitations.
