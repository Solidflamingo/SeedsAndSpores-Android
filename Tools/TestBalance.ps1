# Editor-only playthroughs. Modes 0, 1 and 2 are Easy, Medium and Race.
# -ProbeTail gives the first two boards in each mode fresh lives after defeat.
# -FullSeries probes every board through the last wave, with the same resets.
# Use firstLoss for survival and wave only for coverage. No network peers here.
[CmdletBinding()]
param([ValidateRange(1,32)][int]$Runs=16,[switch]$ProbeTail,[switch]$FullSeries,
      [ValidateRange(0,99999)][int]$Offset=0,
      [string]$Editor='A:\UEAndroid\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath "$PSScriptRoot\..").Path
$jobs=foreach($mode in 0,1,2){
    $prefix=if($FullSeries){"FullBalance"}else{"Balance"}
    $log=Join-Path $root "Saved\$prefix$mode.log"
    $flags='"'+$root+'\SeedsAndSpores.uproject" -game -unattended -nullrhi -NoSound -NoAsyncShaderCompile -nop4 -nosplash -GardenSeries='+$Runs+' -SeriesMode='+$mode+' -abslog="'+$log+'"'
    $flags+=' -SeriesOffset='+$Offset
    if($FullSeries){$flags+=' -AfterLoss'}elseif($ProbeTail){$flags+=' -ProbeTail'}
    $game=Start-Process -FilePath $Editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
    [pscustomobject]@{Game=$game;Log=$log;Mode=$mode}
}
foreach($job in $jobs){
    if(!$job.Game.WaitForExit(3600000)){throw "Timeout. Inspect $($job.Log)"}
    $results=Select-String -LiteralPath $job.Log -Pattern 'Series result='
    if($job.Game.ExitCode -or $results.Count -ne $Runs -or (Select-String -LiteralPath $job.Log -Pattern 'Error:|Fatal error|Ensure condition failed')){
        throw "Incomplete game sequence. Inspect $($job.Log)"
    }
    if($ProbeTail -or $FullSeries){
        $count=if($FullSeries){$Runs}else{2}
        $goal=if($job.Mode -eq 2){40}else{50}
        foreach($line in ($results|Select-Object -First $count)){
            if($line.Line -notmatch "wave=$goal "){throw "Incomplete tail. Inspect $($job.Log)"}
        }
    }
    $results.Line -replace '.*Series result=','run='
}
