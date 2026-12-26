# Launch two independent Unreal Editor game processes. Manual loopback join. LAN discovery can broadcast on the local network.
[CmdletBinding()]
param([string]$Engine='A:\UEAndroid\UE_5.8',[switch]$Interactive)
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$clients=foreach($i in 1,2){
    $arguments='"{0}\SeedsAndSpores.uproject" -game -windowed -ForceRes -nop4 -nosplash -GardenBudgetCheck -ResX=1080 -ResY=540 -GardenTouch -GardenPeer={1} -abslog="{0}\Saved\Room{1}.log" -ExecCmds="t.MaxFPS 30"' -f $PWD.Path,$i
    if ($Interactive) {
        Start-Process -FilePath $exe -ArgumentList $arguments -PassThru
    } else {
        Start-Process -FilePath $exe -ArgumentList "$arguments -VisitCheck -NoSound -NoAsyncShaderCompile -unattended -RenderOffscreen" -WindowStyle Hidden -PassThru
    }
}
if ($Interactive){Write-Host 'Open Multiplayer in both windows. Host on one and join from the other. Ready up, start the race and use Players to visit.';return}
$clients|Wait-Process -Timeout 240
foreach ($i in 1,2) {
    $log=Get-Content -Raw "Saved/Room$i.log"
    if($log -notmatch 'Visit (home|owner) pass=1' -or $log -match 'Fatal error|Visit timeout|Visit bind failed'){throw "Visit check failed. Inspect Saved/Room$i.log"}
}
Write-Host 'Two-client visit passed. Screenshots are in Saved/Local*.png'
} finally { Pop-Location }
