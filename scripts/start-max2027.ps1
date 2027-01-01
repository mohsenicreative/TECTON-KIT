# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

param(
    [string]$MaxRoot = "$env:ProgramFiles\Autodesk\3ds Max 2027",
    [switch]$PrepareOnly
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$exe = Get-Item -LiteralPath "$MaxRoot\3dsmax.exe"
$plugins = Get-Item -LiteralPath "$root\out\max2027\plugins\v42"
foreach ($file in 'TectonPattern.dlm','TectonPanelGrid.dlo') {
    if (!(Test-Path -LiteralPath (Join-Path $plugins.FullName $file) -PathType Leaf)) {
        throw "Build $file with scripts/build-max2027.cmd first."
    }
}
$config = "$root\out\max2027\tecton-v42.ini"
@('[Directories]', "TECTON KIT=$($plugins.FullName)") | Set-Content -LiteralPath $config -Encoding Unicode
"Session plug-in configuration $config"
if (!$PrepareOnly) {
    Start-Process -FilePath $exe.FullName -ArgumentList "-p ""$config"""
}
