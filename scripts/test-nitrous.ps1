# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

# Explicit full-host test. Requires an interactive Windows session and a hardware viewport.
param([string]$MaxRoot = "$env:ProgramFiles\Autodesk\3ds Max 2027", [switch]$Editor, [switch]$Composition, [switch]$Presentation)
$ErrorActionPreference='Stop'
if($Presentation){$Composition=$true}
$root=Split-Path $PSScriptRoot
& "$PSScriptRoot\start-max2027.ps1" -MaxRoot $MaxRoot -PrepareOnly
$run=New-Item -ItemType Directory -Path "$root\out\max-tests\nitrous-$([guid]::NewGuid())"
"Logs: $($run.FullName)"
$config="$root\out\max2027\tecton-v43.ini"
$script=if ($Editor) { "$root\tests\max2027\editor.ms" } else { "$root\tests\max2027\nitrous.ms" }
$marker=if ($Editor) { '^TECTON_PASS editor$' } else { '^TECTON_PASS nitrous$' }
$startup="$run\startup.ms"
$finish=if ($Editor) { 'if not scheduled do quitMAX #noPrompt exitCode:1' } else { 'quitMAX #noPrompt exitCode:0' }
# Only this new process receives the test token. Do not send commands to an existing session.
@"
(
    local env=dotNetClass "System.Environment"
    if (env.GetEnvironmentVariable "TK_NITROUS_DIR")==@"$run" and objects.count==0 do (
        local scheduled=false
        try(scheduled=(fileIn @"$script"))catch(
            local err=createFile @"$run\failure.txt"
            format "%" (getCurrentException()) to:err
            close err
        )
        $finish
    )
)
"@ | Set-Content -LiteralPath $startup -Encoding utf8BOM
$settings=[Diagnostics.ProcessStartInfo]::new("$MaxRoot\3dsmax.exe")
$settings.UseShellExecute=$false
$settings.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
$settings.Environment['TK_NITROUS_DIR']=$run.FullName
foreach($arg in '-q','-silent','-p',$config,'-U','MAXScript',$startup){$settings.ArgumentList.Add($arg)}
if($Composition){
    if($Editor){throw 'Composition timing requires the camera test'}
    $observer=Get-Item "$root\out\max2027\src\integrations\max2027\compositor_probe.exe"
}
$child=[Diagnostics.Process]::Start($settings)
if($Composition){
    $probeArgs=@("$($child.Id)")
    if($Presentation){$probeArgs+='--present'}
    $monitor=Start-Process -FilePath $observer.FullName -ArgumentList $probeArgs -WorkingDirectory $run.FullName -WindowStyle Hidden -PassThru
}
"Started isolated Max process $($child.Id)"
if(!$child.WaitForExit(180000)){throw "Timed out waiting for isolated Max process $($child.Id). Inspect $run"}
if(Test-Path "$run\failure.txt"){throw (Get-Content "$run\failure.txt" -Raw)}
if($Composition){
    if(!$monitor.WaitForExit(5000) -or $monitor.ExitCode -ne 0){throw 'Desktop composition counters unavailable'}
    $frames=Select-String -Path "$run\result.txt" -Pattern '^Pair ticks (\d+)'
    if($frames.Count -ne 96){throw "Expected 96 paired timestamps"}
    $startTick=[long]$frames[0].Matches[0].Groups[1].Value
    $endTick=[long]$frames[-1].Matches[0].Groups[1].Value
    $rows=@(Import-Csv "$run\composition.csv" | Where-Object {[long]$_.ticks -ge $startTick -and [long]$_.ticks -le $endTick})
    if($rows.Count -lt 2){throw 'No overlapping composition samples'}
    $first=$rows[0]
    $last=$rows[-1]
    $ms=1000.0*([long]$last.ticks-[long]$first.ticks)/[long]$first.frequency
    "Process CPU ms $(([long]$last.cpu100ns-[long]$first.cpu100ns)/10000.0)"
    if($Presentation){
        $status=Get-Content "$run\present-status.txt" -Raw
        $events=@(Import-Csv "$run\presents.csv" | Where-Object {[long]$_.ticks -ge $startTick -and [long]$_.ticks -le $endTick})
        "DXGI status $status events $($events.Count)"
        if($status -ne '0' -or !$events.Count){Write-Warning "No DXGI presentation evidence. Desktop and process timing only."}
    }
    "Desktop samples $($rows.Count) span $ms ms refresh interval $(1000.0*[long]$first.refreshTicks/[long]$first.frequency) ms refreshes $([long]$last.refresh-[long]$first.refresh) compositions $([long]$last.compositionFrame-[long]$first.compositionFrame)"
}
Get-Content "$run\result.txt"
if ($child.ExitCode -ne 0 -or !(Select-String -Path "$run\result.txt" -Pattern $marker -Quiet)) {
    throw "Full Max verification failed (exit $($child.ExitCode)). Inspect $run"
}
