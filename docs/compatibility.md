# 3ds Max compatibility and manual setup

## Reference matrix

All rows target x64 Windows 10 or 11 and Windows SDK **10.0.19041.0** per the [Autodesk 2027 requirements table](https://help.autodesk.com/cloudhelp/2027/ENU/MAXDEV-Developer/files/about_the_3ds_max_sdk/sdk_requirements.html). Use the SDK for the specific host year. These are vendor baselines, not a list of supported TECTON KIT builds.

| Max / SDK | Visual Studio reference | Toolset | Qt | Managed runtime | Status |
| --- | --- | --- | --- | --- | --- |
| 2027 / 29 | 2022 17.14.13 | v143, C++20 | 6.8.3 | .NET 10 | Development target |
| 2026 / 28 | 2022 17.8.3 | v143 | 6.5.3 | .NET 8 | Deferred |
| 2025 / 27 | 2022 17.8.3 | v143 | 6.5.3 | Framework 4.8 | Deferred |
| 2023 / 25 | 2019 16.10.4 | v142 | 5.15.1 | Framework 4.8 | Deferred |

The table only specifies C++20 for 2027 among these rows. Verify older language modes against each sample. In particular, the [2025 Japanese table](https://help.autodesk.com/cloudhelp/2025/JPN/MAXDEV-Developer/files/about_the_3ds_max_sdk/sdk_requirements.html) lists 22621 for that year. Check the actual project before targeting 2025. Autodesk identifies [2026 as a breaking change](https://help.autodesk.com/cloudhelp/2027/ENU/MAXDEV-Developer/files/what_s_new/whats_new_3dsmax_2026_sdk.html).

## Windows build prerequisites

1. Open [Autodesk 3ds Max API downloads](https://aps.autodesk.com/developer/overview/3ds-max-api). Under **SDKs and tools** select the **3ds Max 2027 SDK** for Windows, using the previous releases section if needed. Use the native C++ kit. Review its terms, extract the package if archived and run the supplied installer. Include headers, x64 libraries, howto and samples. Use the default sibling directory or another directory outside this repository. See the [official directory layout](https://help.autodesk.com/cloudhelp/2027/ENU/MAXDEV-Developer/files/about_the_3ds_max_sdk/directory_structure.html).
2. In PowerShell 7 from the repo run `./scripts/audit.ps1`. For a custom path run `./scripts/audit.ps1 -SdkRoot 'D:\SDKs\Max2027'` with your actual directory. The script also checks a nested maxsdk folder. Verify include/max.h, include/maxversion.h, release core.lib and sample projects. If a check fails, inspect the installed tree for layout changes before reinstalling.
3. Only if missing, use [Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/) Installer → Modify → Desktop development with C++. Select MSVC v143 x64/x86, C++ CMake tools for Windows and Windows 10 SDK 10.0.19041.0. See the [Windows SDK archive](https://developer.microsoft.com/en-us/windows/downloads/sdk-archive/) if absent. Use [CMake](https://cmake.org/download/) 3.27+ for the presets. Run `./scripts/test-vs2022.ps1` with the bundled tools.
4. For the native plug-ins, install the v143 x64/x86 14.38 toolset (14.38.33130) and CMake tools in the same Visual Studio or Build Tools installation. The build script selects the exact toolset used by the SDK sample. The vendor reference above describes the IDE baseline.
5. Use [Qt 6.8.3](https://www.qt.io/download) for MSVC 2022 x64. The build looks under C:/Qt/6.8.3/msvc2022_64. See [native setup](max2027.md) for custom paths. The host supplies its own Qt runtime. Keep the development kit outside the Max installation.

## Optional SDK sample

Build the Autodesk fp_basics sample from a PowerShell session with MSBuild available. The following uses embedded debug information and redirects outputs into the checkout. The project does not redistribute the sample.

~~~powershell
$s = "$env:ProgramFiles\Autodesk\3ds Max 2027 SDK\maxsdk"
$dir = "$PWD\out\sdk2027-v143-1438"
New-Item -ItemType Directory -Force "$dir\symbols" | Out-Null
$previous = $env:_CL_
try {
    $env:_CL_ = '/Z7'
    msbuild "$s\howto\functionpublishing\simplefp\fp_basics.vcxproj" /p:Configuration=Release /p:Platform=x64 "/p:OutDir=$dir\bin\" "/p:IntDir=$dir\obj\" "/p:MaxSDK=$s" /p:PostBuildEventUseInBuild=false /p:VCToolsVersion=14.38.33130 "/p:MaxPdbDir=$dir\symbols\" /p:PreferredToolArchitecture=x64
    if ($LASTEXITCODE) { throw 'Sample build failed' }
} finally { $env:_CL_ = $previous }
~~~

## Native verification

The exact 14.38 build passed the official sample test in 3ds Max 2027.1 Batch. The native grid passed desktop creation, viewport editing and animation checks. The Windows debugger resolved symbols from the loaded DLO. Batch verified physical dimensions, fresh-process scene loading and Scanline rendering. The v30 verification also covered Tecton Floor in Batch and a separate full Max 2027.1 process for Nitrous display. Batch has no active viewport. See the [reproduction guide](max2027.md) and [measured workloads](performance.md#v30-mixed-panel-pressure). Other host versions remain unverified.

## Checklist for further host versions

Inspect version macros, plug-in exports, class descriptors, ownership and lifecycle declarations, imported property sheets, toolset, Windows SDK, runtime library, iterator debug level, defines, language mode and linker inputs. Compare the actual installed servicing build with the reference. Keep output and intermediates private. Review post-build actions before running MSBuild on a small official howto project in Release x64. Confirm DLL dependencies, symbol loading and registration in an isolated test session before starting the adapter.

Use a disposable scene. Record the exact build and load steps, including any differences from the sample. Check [Plug-in Manager discovery](https://help.autodesk.com/view/MAXDEV/2027/ENU/?guid=GUID-21C944F4-850F-4879-BBB7-A4794C4D1B08) and evaluate a per-user ApplicationPlugins bundle with PackageContents.xml and explicit host bounds before release. Avoid writing into the host installation. SDK files and vendor samples stay local.
