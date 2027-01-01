# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

param(
    [ValidateSet('control','registered','sample','grid','physical','pattern','gallery','polygon','layers','repeat','motif','variants','surface','edges','inspection','path','openings','bending','conform','direct','performance','viewport')][string]$Test = 'grid',
    [string]$MaxRoot = "$env:ProgramFiles\Autodesk\3ds Max 2027",
    [string]$PluginDir,
    [string]$LegacyOutline,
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
    $PluginDir = "$root\out\max2027\plugins\v41"
    $file = 'TectonPanelGrid.dlo'
    if ($Test -in @('registered','pattern','gallery','polygon','layers','repeat','motif','variants','surface','edges','inspection','path','openings','bending','conform','direct','performance','viewport')) { $file = 'TectonPattern.dlm' }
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
    if ($Test -eq 'pattern') {
        $stages += 'pattern-reopen'
        if ($PreviousDistribution) { Copy-Item -LiteralPath $PreviousDistribution -Destination "$run\v3.max" }
        if ($PreviousPattern) { Copy-Item -LiteralPath $PreviousPattern -Destination "$run\previous.max" }
        if ($LegacyOutline) { Copy-Item -LiteralPath $LegacyOutline -Destination "$run\legacy.max" }
    }
    $options = @()
    if ($Test -eq 'control') {
        $empty = New-Item -ItemType Directory "$run\empty"
        @('[Directories]',"Control=$($empty.FullName)") | Set-Content -Encoding Unicode "$run\plugin.ini"
        $options = @('-p', "$run\plugin.ini")
    } elseif ($file -eq 'TectonPattern.dlm') {
        @('[Directories]',"TECTON KIT=$PluginDir") | Set-Content -Encoding Unicode "$run\plugin.ini"
        $options = @('-p', "$run\plugin.ini")
    }
    foreach ($stage in $stages) {
        $logs = $run
        if ($stage -ne $Test) { $logs = (New-Item -ItemType Directory "$run\reopen").FullName }
        $previousTrace = $env:TK_BATCH_TRACE
        $events = [ordered]@{}
        try {
            $env:TK_BATCH_TRACE = [guid]::NewGuid().ToString('N')
            foreach ($phase in 'initialized','observers','shutdown','drained','scriptStopped','beforePlugins','unloading','cleanup') {
                $name = "Local\TectonBatch_$($env:TK_BATCH_TRACE)_$phase"
                $events[$phase] = [Threading.EventWaitHandle]::new($false,'ManualReset',$name)
            }
            & "$MaxRoot\3dsmaxbatch.exe" "$root\tests\max2027\$stage.ms" @options -listenerLog "$logs\listener.log" -log "$logs\max.log" > "$logs\batch.log"
            $code = $LASTEXITCODE
            $marker = if (Test-Path "$logs\listener.log") {
                Select-String -LiteralPath "$logs\listener.log" -SimpleMatch "TECTON_PASS $stage "
            }
            $report = [ordered]@{ stage=$stage; exitCode=$code; marker=[bool]$marker }
            foreach ($phase in $events.Keys) { $report[$phase] = $events[$phase].WaitOne(0) }
            $report.isolatedProfile = [bool]$IsolatedProfile
            if (Test-Path "$logs\max.log") {
                $report.packages = @(Select-String -LiteralPath "$logs\max.log" -SimpleMatch 'Successfully loaded plugin package').Count
                $report.wrapperException = [bool](Select-String -LiteralPath "$logs\max.log" -SimpleMatch 'MXSWrapperBase Exception' -Quiet)
            }
            $report | ConvertTo-Json | Set-Content "$logs\lifecycle.json"
            if ($code -ne 0 -or !$marker) {
                throw "Max $stage test failed (exit $code, marker $([bool]$marker)). Inspect $logs"
            }
            if ($Test -eq 'control' -and $report.initialized) {
                throw "Unexpected Pattern initialization in native control. Inspect $logs"
            }
            if ($Test -eq 'registered' -and (!$report.initialized -or !$report.observers -or !$report.shutdown -or
                !$report.drained -or !$report.unloading -or !$report.cleanup)) {
                throw "Incomplete registered control lifecycle. Inspect $logs"
            }
            $marker.Line
        } finally {
            $env:TK_BATCH_TRACE = $previousTrace
            foreach ($eventHandle in $events.Values) { $eventHandle.Dispose() }
        }
    }
} finally {
    if ($IsolatedProfile) { $env:ADSK_3DSMAX_APPDATA_DIR = $oldProfile }
    $env:TK_PLUGIN_DIR = $oldDir
    $env:TK_TEST_DIR = $oldRun
}
