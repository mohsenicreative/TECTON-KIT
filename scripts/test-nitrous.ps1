# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

# Explicit full-host test. Requires an interactive Windows session and a hardware viewport.
param([string]$MaxRoot = "$env:ProgramFiles\Autodesk\3ds Max 2027")
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
& "$PSScriptRoot\start-max2027.ps1" -MaxRoot $MaxRoot -PrepareOnly
$run=New-Item -ItemType Directory -Path "$root\out\max-tests\nitrous-$([guid]::NewGuid())"
"Logs: $($run.FullName)"
$config="$root\out\max2027\tecton-v27.ini"
$script="$root\tests\max2027\nitrous.ms"
$startup="$run\startup.ms"
# Only this new process receives the test token. Do not send commands to an existing session.
@"
(
    local env=dotNetClass "System.Environment"
    if (env.GetEnvironmentVariable "TK_NITROUS_DIR")==@"$run" and objects.count==0 do (
        try(fileIn @"$script")catch(
            local err=createFile @"$run\failure.txt"
            format "%" (getCurrentException()) to:err
            close err
        )
        quitMAX #noPrompt exitCode:0
    )
)
"@ | Set-Content -LiteralPath $startup -Encoding utf8BOM
$settings=[Diagnostics.ProcessStartInfo]::new("$MaxRoot\3dsmax.exe")
$settings.UseShellExecute=$false
$settings.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
$settings.Environment['TK_NITROUS_DIR']=$run.FullName
foreach($arg in '-q','-silent','-p',$config,'-U','MAXScript',$startup){$settings.ArgumentList.Add($arg)}
$child=[Diagnostics.Process]::Start($settings)
"Started isolated Max process $($child.Id)"
if(!$child.WaitForExit(180000)){throw "Timed out waiting for isolated Max process $($child.Id). Inspect $run"}
if(Test-Path "$run\failure.txt"){throw (Get-Content "$run\failure.txt" -Raw)}
Get-Content "$run\result.txt"
if ($child.ExitCode -ne 0 -or !(Select-String -Path "$run\result.txt" -Pattern '^TECTON_PASS nitrous$' -Quiet)) {
    throw "Nitrous verification failed (exit $($child.ExitCode)). Inspect $run"
}
