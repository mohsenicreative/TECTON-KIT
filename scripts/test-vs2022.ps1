# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

$ErrorActionPreference = 'Stop'
$locator = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $locator -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
if (!$vs) { throw 'VS 2022 with C++ and CMake tools required.' }
$bin = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
Push-Location "$PSScriptRoot\.."
try {
    & "$bin\cmake.exe" --preset vs2022
    if ($LASTEXITCODE) { throw 'Configure failed' }
    & "$bin\cmake.exe" --build --preset vs2022
    if ($LASTEXITCODE) { throw 'Build failed' }
    & "$bin\ctest.exe" --preset vs2022
    if ($LASTEXITCODE) { throw 'Tests failed' }
} finally { Pop-Location }
