# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

# PowerShell 7. Writes only to the pipeline. Supply custom SDK roots if needed.
param([string[]]$SdkRoot = @(), [string]$QtRoot = "$env:SystemDrive\Qt")
"Local inventory $(Get-Date -Format o) | PowerShell $($PSVersionTable.PSVersion)"
"OS $([Environment]::OSVersion.VersionString) $([Runtime.InteropServices.RuntimeInformation]::OSArchitecture)"
try {
    Get-CimInstance Win32_OperatingSystem -ErrorAction Stop | ForEach-Object {
        "$($_.Caption) visible RAM $([math]::Round($_.TotalVisibleMemorySize/1MB,2)) GiB"
    }
    Get-CimInstance Win32_Processor | ForEach-Object { "$($_.Name) $($_.NumberOfCores) cores $($_.NumberOfLogicalProcessors) threads" }
    Get-CimInstance Win32_VideoController | ForEach-Object { "$($_.Name) driver $($_.DriverVersion)" }
} catch { "CIM unavailable. CPU, RAM and display inventory incomplete." }
foreach ($isa in 'Sse2','Sse42','Avx','Avx2','Fma','Avx512F') {
    $type = "System.Runtime.Intrinsics.X86.$isa" -as [type]
    if ($type) { "$isa $($type::IsSupported)" } else { "$isa unknown" }
}
Get-PSDrive -PSProvider FileSystem | Where-Object Name -Match '^[A-Z]$' | ForEach-Object {
    "$($_.Name) free $([math]::Round($_.Free/1GB)) GiB"
}
foreach ($tool in 'git','python','g++','clang++','cl','msbuild','cmake','ctest','ninja','dxc','nvcc','vcpkg','conan','windbg','gdb','clang-format','clang-tidy','qmake','dotnet') {
    $app = Get-Command $tool -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($app) { "$tool $($app.Source) $($app.Version)" } else { "$tool off PATH or absent" }
}
$pf86 = [Environment]::GetFolderPath('ProgramFilesX86')
$locator = "$pf86\Microsoft Visual Studio\Installer\vswhere.exe"
function Show-InventoryFile([string]$pattern) {
    Get-Item -Path $pattern -ErrorAction SilentlyContinue | ForEach-Object { "$($_.FullName) $($_.VersionInfo.FileVersion)" }
}
if (Test-Path $locator) {
    foreach ($vs in (& $locator -products '*' -format json | ConvertFrom-Json)) {
        "$($vs.displayName) $($vs.installationVersion)"
        foreach ($file in 'VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe','MSBuild\Current\Bin\MSBuild.exe',
            'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe','Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe',
            'VC\Tools\Llvm\x64\bin\clang*.exe','VC\vcpkg\vcpkg.exe','Common7\IDE\devenv.exe','Team Tools\Performance Tools\VSPerfCmd.exe') {
            Show-InventoryFile "$($vs.installationPath)\$file"
        }
    }
} else { 'vswhere unavailable' }
$kits = "$pf86\Windows Kits\10"
foreach ($file in 'Include\*\um\d3d12.h','Lib\*\um\x64\d3d12.lib','bin\*\x64\dxc.exe','Debuggers\x64\windbg.exe') {
    Show-InventoryFile "$kits\$file"
}
Show-InventoryFile "$env:ProgramFiles\Microsoft PIX\*\WinPixGpuCapturer.dll"
Show-InventoryFile "$env:ProgramFiles\NVIDIA Corporation\Nsight*"
if (Get-Command nvidia-smi -ErrorAction SilentlyContinue) {
    nvidia-smi --query-gpu=name,driver_version,memory.total,compute_cap --format=csv
}
Get-Item "$env:ProgramFiles\NVIDIA GPU Computing Toolkit\CUDA\*\bin\nvcc.exe" -ErrorAction SilentlyContinue | ForEach-Object {
    & $_.FullName --version
    & $_.FullName --list-gpu-code
}
"Qt desktop kits under $QtRoot"
$qtKits = @(Get-Item "$QtRoot\*\msvc*_64" -ErrorAction SilentlyContinue)
if (!$qtKits) { 'No MSVC x64 Qt kits found at this root.' }
foreach ($kit in $qtKits) {
    $major = $kit.Parent.Name.Split('.')[0]
    $required = @('bin\qmake.exe','bin\moc.exe','bin\uic.exe','bin\rcc.exe',
        'include\QtCore\qglobal.h','include\QtWidgets\QWidget',
        "lib\Qt${major}Core.lib","lib\Qt${major}Gui.lib","lib\Qt${major}Widgets.lib",
        "lib\cmake\Qt$major\Qt${major}Config.cmake","bin\Qt${major}Core.dll")
    $missing = @($required | Where-Object { !(Test-Path -LiteralPath (Join-Path $kit.FullName $_) -PathType Leaf) })
    if ($missing) { "$($kit.FullName) missing $($missing -join ', ')" }
    else { Show-InventoryFile "$($kit.FullName)\bin\Qt${major}Core.dll" }
}
"QtMsBuild default targets present: $(Test-Path "$env:LOCALAPPDATA\QtMsBuild\qt.targets")"
$adsk = "$env:ProgramFiles\Autodesk"
foreach ($file in '3dsmax.exe','3dsmaxbatch.exe','Qt?Core.dll','plugins') {
    Show-InventoryFile "$adsk\3ds Max ????\$file"
}
Show-InventoryFile "$env:ProgramData\Autodesk\ApplicationPlugins"
Show-InventoryFile "$env:APPDATA\Autodesk\ApplicationPlugins"
$SdkRoot += @(Get-Item "$adsk\3ds Max ???? SDK" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty FullName)
$SdkRoot += @(Get-ChildItem Env: | Where-Object Name -Match '^(3DSMAX_\d+_SDK_PATH|MAXSDK.*)$' | Select-Object -ExpandProperty Value)
if (!$SdkRoot) { 'No Max SDK detected in default locations or SDK environment variables.' }
foreach ($root in ($SdkRoot | Sort-Object -Unique)) {
    if (Test-Path "$root\maxsdk") { $root = "$root\maxsdk" }
    "SDK candidate $root"
    foreach ($item in 'include\max.h','include\maxversion.h','lib\x64\Release\core.lib','lib\x64\Release\geom.lib','lib\x64\Release\maxutil.lib','lib\x64\Release\paramblk2.lib','samples','howto') {
        "$item $(Test-Path -LiteralPath "$root\$item")"
    }
    Select-String -Path "$root\include\maxversion.h" -Pattern '^\s*#define\s+MAX_VERSION_MAJOR\s+\d+' -ErrorAction SilentlyContinue |
        Select-Object -ExpandProperty Line
    Select-String -Path "$root\ProjectSettings\propertySheets\3dsmax*.props" -Pattern '^\s*<(PlatformToolset|WindowsTargetPlatformVersion|LanguageStandard|QTVER|VCToolsVersion)\b' -ErrorAction SilentlyContinue |
        ForEach-Object { $_.Line.Trim() } | Sort-Object -Unique
    foreach ($folder in 'howto','samples') {
        $projects = @(Get-ChildItem "$root\$folder" -Filter *.vcxproj -Recurse -ErrorAction SilentlyContinue)
        "$folder C++ projects: $($projects.Count)"
    }
}
