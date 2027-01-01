# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0

# Sample the same process after every eviction cycle. Keep raw observations local.
param([string]$Executable = "$PSScriptRoot\..\out\vs2022\RelWithDebInfo\pattern_tests.exe")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$report = New-Item -ItemType Directory -Path "$root\out\pressure-$([guid]::NewGuid())"
$settings = [Diagnostics.ProcessStartInfo]::new((Get-Item -LiteralPath $Executable).FullName)
$settings.UseShellExecute = $false
$settings.CreateNoWindow = $true
$settings.RedirectStandardOutput = $true
$settings.ArgumentList.Add('pressure_soak')
$child = [Diagnostics.Process]::Start($settings)
try {
    $samples = while ($null -ne ($line = $child.StandardOutput.ReadLine())) {
        if ($line -match '^edits (\d+) total hits (\d+)$') {
            $child.Refresh()
            [pscustomobject]@{
                edits = [int]$Matches[1]
                hits = [long]$Matches[2]
                privateBytes = $child.PrivateMemorySize64
                peakWorkingSet = $child.PeakWorkingSet64
            }
        }
    }
    $child.WaitForExit()
    $samples | Export-Csv "$report\memory.csv"
    if ($child.ExitCode -ne 0 -or $samples.Count -ne 500 -or $samples[-1].edits -ne 12000) {
        throw "Incomplete pressure run. Inspect $report"
    }
    "Memory samples in $report"
    $samples[0,49,249,499] | Format-Table
} finally {
    $child.Dispose()
}
