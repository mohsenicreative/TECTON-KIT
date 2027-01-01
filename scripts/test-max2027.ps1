# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

param(
    [ValidateSet('control','sample','grid','physical','floor','gallery','polygon','layers','repeat','motif','variants','surface','edges','inspection','path','openings','bending','conform','direct','performance','viewport')][string]$Test = 'grid',
    [string]$MaxRoot = "$env:ProgramFiles\Autodesk\3ds Max 2027",
    [string]$PluginDir,
    [string]$LegacyFloor,
    [string]$PreviousPattern,
    [string]$PreviousDistribution,
    [string]$PreviousVariants,
    [string]$PreviousMotif,
    [string]$PreviousRepeat,
    [string]$PreviousLayers,
    [string]$PreviousGallery,
    [switch]$IsolatedProfile
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if ($Test -eq 'sample') {
    if (!$PluginDir) { $PluginDir = "$root\out\sdk2027-v143-1438\bin" }
    $file = 'fp_basics.gup'
} else {
    if ($PluginDir) { throw 'Only the official sample accepts a custom directory.' }
    $PluginDir = "$root\out\max2027\plugins\v28"
    $file = 'TectonKit.dlo'
    if ($Test -in @('floor','gallery','polygon','layers','repeat','motif','variants','surface','edges','inspection','path','openings','bending','conform','direct','performance','viewport')) { $file = 'TectonFloor.dlm' }
}
$plugin = if ($Test -ne 'control') { Get-Item -LiteralPath "$PluginDir\$file" }
$run = Join-Path "$root\out\max-tests" "$Test-$([guid]::NewGuid())"
New-Item -ItemType Directory $run | Out-Null
"Logs: $run"
$oldDir = $env:TK_PLUGIN_DIR
$oldRun = $env:TK_TEST_DIR
$oldProfile = $env:ADSK_3DSMAX_APPDATA_DIR
try {
    if ($IsolatedProfile) {
        $env:ADSK_3DSMAX_APPDATA_DIR = (New-Item -ItemType Directory -Path "$run\profile").FullName
    }
    $env:TK_PLUGIN_DIR = $plugin.DirectoryName
    $env:TK_TEST_DIR = $run
    $stages = @($Test)
    if ($Test -in @('layers')) {
        # Write exact endpoints independently of Max's output color transform.
        Add-Type -AssemblyName System.Drawing
        $mask = [System.Drawing.Bitmap]::new(6,2)
        try {
            foreach ($y in 0..1) {
                foreach ($x in 0..5) {
                    $color = if ($x -lt 3) { [System.Drawing.Color]::Black } else { [System.Drawing.Color]::White }
                    $mask.SetPixel($x,$y,$color)
                }
            }
            $mask.Save("$run\gradient.png",[System.Drawing.Imaging.ImageFormat]::Png)
        } finally { $mask.Dispose() }
        $stages += "$Test-reopen"
    }
    if ($Test -eq 'viewport') { $stages += 'viewport-reopen' }
    if ($Test -eq 'performance') { $stages += 'performance-reopen' }
    if ($Test -eq 'direct') { $stages += 'direct-reopen' }
    if ($Test -eq 'conform') { $stages += 'conform-reopen' }
    if ($Test -eq 'bending') { $stages += 'bending-reopen' }
    if ($Test -eq 'openings') { $stages += 'openings-reopen' }
    if ($Test -eq 'path') { $stages += 'path-reopen' }
    if ($Test -eq 'inspection') { $stages += 'inspection-reopen' }
    if ($Test -eq 'edges') { $stages += 'edges-reopen' }
    if ($Test -eq 'surface') {
        $stages += 'surface-reopen'
        if ($PreviousVariants) { Copy-Item -LiteralPath $PreviousVariants -Destination "$run\v9.max" }
    }
    if ($Test -eq 'variants') {
        $stages += 'variants-reopen'
        if ($PreviousMotif) { Copy-Item -LiteralPath $PreviousMotif -Destination "$run\v8.max" }
    }
    if ($Test -eq 'motif') {
        $stages += 'motif-reopen'
        if ($PreviousRepeat) { Copy-Item -LiteralPath $PreviousRepeat -Destination "$run\v7.max" }
    }
    if ($Test -eq 'repeat') {
        $stages += 'repeat-reopen'
        if ($PreviousLayers) { Copy-Item -LiteralPath $PreviousLayers -Destination "$run\v6.max" }
    }
    if ($Test -eq 'polygon') {
        $stages += 'polygon-reopen'
        if ($PreviousGallery) { Copy-Item -LiteralPath $PreviousGallery -Destination "$run\v4.max" }
    }
    if ($Test -eq 'physical') { $stages += 'reopen' }
    if ($Test -eq 'floor') {
        $stages += 'pattern-reopen'
        if ($PreviousDistribution) { Copy-Item -LiteralPath $PreviousDistribution -Destination "$run\v3.max" }
        if ($PreviousPattern) { Copy-Item -LiteralPath $PreviousPattern -Destination "$run\previous.max" }
        if ($LegacyFloor) { Copy-Item -LiteralPath $LegacyFloor -Destination "$run\legacy.max" }
    }
    $options = @()
    if ($Test -eq 'control') {
        $empty = New-Item -ItemType Directory "$run\empty"
        @('[Directories]',"Control=$($empty.FullName)") | Set-Content -Encoding Unicode "$run\plugin.ini"
        $options = @('-p', "$run\plugin.ini")
    } elseif ($file -eq 'TectonFloor.dlm') {
        @('[Directories]',"TECTON KIT=$PluginDir") | Set-Content -Encoding Unicode "$run\plugin.ini"
        $options = @('-p', "$run\plugin.ini")
    }
    foreach ($stage in $stages) {
        $logs = $run
        if ($stage -ne $Test) { $logs = (New-Item -ItemType Directory "$run\reopen").FullName }
        & "$MaxRoot\3dsmaxbatch.exe" "$root\tests\max2027\$stage.ms" @options -listenerLog "$logs\listener.log" -log "$logs\max.log" > "$logs\batch.log"
        if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath "$logs\listener.log" -SimpleMatch "TECTON_PASS $stage " -Quiet)) {
            throw "Max $stage test failed (exit $LASTEXITCODE). Inspect $logs"
        }
        (Select-String -LiteralPath "$logs\listener.log" -SimpleMatch "TECTON_PASS $stage ").Line
    }
} finally {
    if ($IsolatedProfile) { $env:ADSK_3DSMAX_APPDATA_DIR = $oldProfile }
    $env:TK_PLUGIN_DIR = $oldDir
    $env:TK_TEST_DIR = $oldRun
}
