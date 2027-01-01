# Development and verification

For the optional native object, see [3ds Max 2027 development and Batch tests](max2027.md).

## Automated source checks

Run `python scripts/check-source.py` from a Git checkout with Python 3.10 or later. It checks the tracked file list, required notices, selected version references and local documentation targets. It reads the working files, so use a clean checkout for release review. Its filename filter cannot detect every private file or assess redistribution rights.

The [CPU workflow](../.github/workflows/core.yml) builds the standalone targets on Windows and Linux and repeats the execution, sustained editing, pressure and viewport tests. The workflow has read-only repository access. It does not build Max modules, publish packages or upload binaries.

On Windows run `scripts\test-asan.cmd` from the repository root with Visual Studio C++ AddressSanitizer and CMake installed. This uses the standalone `out/asan` directory. An instrumented execution test can take considerably longer. For a compatible GCC or Clang toolchain, configure a separate build with `-DTECTON_ASAN=ON`. CMake rejects combining instrumentation with the Max adapter.

## CPU builds

CMake 3.27+, C++20 and CTest. No dependency fetching. Run at the root. Use separate build directories for distinct compilers. Presets set RelWithDebInfo for the documented builds. This standardizes build inputs without promising byte-identical binaries.

On Windows use `pwsh -NoProfile -File scripts/test-vs2022.ps1`. It locates bundled CMake via vswhere, so no global PATH edit is needed. With CMake and CTest already on PATH the equivalent is

~~~powershell
cmake --preset vs2022
cmake --build --preset vs2022
ctest --preset vs2022
~~~

The VS preset uses v143 and the [generator platform SDK selector](https://cmake.org/cmake/help/latest/variable/CMAKE_GENERATOR_PLATFORM.html). See [manual prerequisites](compatibility.md). No Max SDK is needed for CPU tests.

For [Ninja](https://ninja-build.org/) and GCC in a configured shell

~~~sh
cmake --preset ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_COMPILE_WARNING_AS_ERROR=ON
cmake --build --preset ninja
ctest --preset ninja
~~~

If using MSYS2 UCRT64 with other Windows tools, put its bin directory first in a temporary PowerShell session to prevent compiler subprocess DLL conflicts. For the VS-bundled Ninja and CMake, run this first

~~~powershell
$locator = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $locator -latest -products '*' -version '[17.0,18.0)' -property installationPath
$tools = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake"
$env:Path = "$(Split-Path (Get-Command g++).Source);$tools\CMake\bin;$tools\Ninja;$env:Path"
~~~

Use `cmake --fresh --preset ninja ...` to recreate a stale configuration. Build products belong in out/. Use CMakeUserPresets.json for private overrides. Format C++ with clang-format 19. Run thirty CPU suites after changes. The continuity suite covers seam cut areas, clearance, stepped boundaries, vertical sheets, mitered offsets, UV parity and overlapping chart recovery. The seam_edits suite compares a cached elliptical wall with a serial rebuild for 54 seam positions and direction combinations, then checks recovery after an invalid cut. The Max preset adds normal and 200% offscreen Qt runs. The shading suite checks 51,200 corrugated triangles against analytical normals, then cancels during adjacency construction, smoothing and normal accumulation. Run `pattern_tests shading_benchmark` for 21 timed passes. The pressure suite compares mixed mesh and rounded motif components against serial output while cycling the panel allowance. Run `pattern_tests pressure_benchmark` for 1,200 edits and 50 evictions. After building the VS preset, run `pwsh -NoProfile -File scripts/test-pressure.ps1` for 12,000 edits and process memory samples at 500 eviction cycles. Each run creates a new CSV below out/. The sustained suite alternates edits across two row sets and checks serial parity, cache limits, reuse and eviction. Run `pattern_tests sustained_benchmark` for 240 edits. Its hit counters measure reuse separately from elapsed time. The opt-in `pattern_tests scale_benchmark` retains ten independent 10,000-panel layouts, verifies topology and placement counts and reports median CPU generation and detail planning times. Run it separately from Max for comparable timings. Repeat pattern.viewport to stress background publication, cancellation and shutdown. The execution suite checks serial and threaded parity, cancellation, reuse, invalidation, proxy and instance output. The execution fixture also compares mapped, rounded panels across flexible, rigid and chord paths with fresh serial results. It verifies local edits, route and shading invalidation, and disabling retention. Run the built pattern_tests executable with execution_benchmark for five repetitions each of serial reference, one-worker cold, four-worker cold, warm cache, eight-worker cold, Auto and Maximum runs. A final timing pair measures a 96-candidate sample and the following refinement separately. Repeat the execution suite with ctest -R pattern.execution --repeat until-fail:30 to stress concurrent requests, parity and teardown. See [performance](performance.md) for the fixture and scope. The direct suite checks selected area, holes, disconnected selections, invalid topology, curved refinement, cache invalidation and developed spacing. Run the built pattern_tests executable with projection_benchmark to compare five thickness edits with and without a prepared target. The benchmark checks identical geometry, reports median times and imposes no timing threshold. The conform suite checks a sloped plane, a curved strip, reversed winding, face selection, missing and overlapping hits, reach, topology, normals, materials and UV subdivision. The bending suite checks tangent and chord placement, joint clearances, seams, cutouts, mesh variants, mapping and invalid settings. The openings suite checks door thresholds, hole sizes, offsets, reversed input, invalid positions and watertight cuts across a bend. The path suite checks watertight cuts at bend stations, volume, seam wrapping, helper and spline projection, corner treatments, UV winding across twenty patterns, invalid routes and budgets. The inspection suite covers gap fitting, layer weights, cache reuse, source movement, overlap warnings and bounded scans. Run `pattern_tests collision_benchmark` to compare direct and indexed scans and verify 100,000 panels with clear joints, known collisions, incremental edits and nested boxes. Run the built pattern_tests executable with inspection_benchmark for a seven-edit CPU timing comparison. The opt-in benchmark checks identical output and has no timing threshold. The surface suite covers channel independence, physical repeats, deterministic jitter, material choices, projected winding on transformed cuts, capture overrides and resource limits. The variants suite checks 10,000 signed addresses, zero weights, seed changes, independent map indices, face ranges, geometry limits and budget rejection. The motif suite covers signed addresses, seeded dimensions, rotated elements, normalization, topology, whole-mesh containment, holes, transforms and budgets. The Max build adds offscreen Qt gallery, library search, canvas dragging, variant editing, motif, repeat and layer editor checks plus JSON validation and atomic file round trips in a single test. The layer suite covers weighted transforms, singular and reflected frames, source sampling, ordered occupancy, stable gates and invalid data. The procedural suite checks periodic addresses, three-axis offsets, entering candidates, post-pose containment, paired edges and analytical volumes under compound rotations. Polygon tests cover 120 pattern and angle combinations, hole area, signed volume, edge pairing, split cuts, periodicity, resource limits and separating axes between neighboring panels. The edge suite checks signed volume, narrow cuts, holes, fallback behavior, shading, UV continuity, winding and materials. Placement tests include open checker cells and alternating two-strip blocks. Distribution tests pin signed seed samples, joint positions, density monotonicity, height limits and invalid options. Pattern tests check hole and concavity clipping, edge pairing, signed volume, deterministic order, resource limits and 34 layouts and 117 signed offset combinations against independent area sampling, two-row periodicity, cut thresholds and split-piece removal. The four grid suites remain regression fixtures. Grid tests cover fixture dimensions, edge pairing and winding, invalid parameters and malformed meshes, index/extent/payload limits and two identical 10,000-panel runs. Assertions are active in optimized builds. Determinism means identical results within each build. No cross-compiler bitwise comparison has been made.

## Local inventory

PowerShell 7, no elevation normally needed. The script reads standard install locations, environment hints, executable metadata and hardware queries. Restricted CIM or custom paths can produce incomplete results. Review before sharing.

~~~powershell
New-Item -ItemType Directory -Force .local | Out-Null
./scripts/audit.ps1 | Set-Content .local/audit.txt
~~~

Optional D3D12 check from an x64 VS 2022 Native Tools prompt with Windows SDK 10.0.26100.0 selected, after creating out/ with a build

~~~bat
cl /nologo /EHsc /W4 /std:c++20 tools\d3d12_probe.cpp /Foout\probe.obj /Feout\probe.exe d3d12.lib
out\probe.exe
~~~

This queries the default adapter via [CheckFeatureSupport](https://learn.microsoft.com/en-us/windows/desktop/api/d3d12/ne-d3d12-d3d12_feature). Shader model queries stop at 6.7. DXC, [PIX](https://devblogs.microsoft.com/pix/download/), [CUDA](https://developer.nvidia.com/cuda-downloads) and Nsight are future profiling or backend tools. Check the [CUDA compiler matrix](https://docs.nvidia.com/cuda/archive/13.0.2/pdf/CUDA_Installation_Guide_Windows.pdf) and local crt/host_config.h before enabling NVCC. Never bypass compiler guards.

## Benchmark plan

Run `pattern_tests single_benchmark` in RelWithDebInfo to check the candidate and byte limits, one cold layout and 30 identical warm runs with 100,000 panels. Each warm run checks exact mesh equality and complete panel reuse. The second phase alternates a point helper between two positions for 30 edits, comparing each result with a serial reference and checking field, panel and assembly reuse counts. It repeats the edit sequence with 16 MiB of cache to exercise partial retention. The [Max fixture](performance.md#one-modifier-with-100000-panels) checks a localized edit against a cache-disabled rebuild.

For broader coverage, add a separate release harness for 1, 1,000, 10,000 and 100,000 panels within an explicit budget. Verify counts and geometry before timing. Record revision, compiler flags, hardware, memory peak, cold latency and median/p95 of at least 30 warm runs. Separate generation, validation, conversion and viewport timings. Include transfers, device allocation, fallback and cancellation when supported. CTest wall times are not benchmarks.
