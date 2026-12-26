param(
    [string]$Editor='A:\UEAndroid\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe',
    [ValidateSet('Phone','Pad','Android')][string[]]$Devices=@('Phone','Pad','Android'),
    [ValidateSet('Touch','Menu','Edges','School')][string[]]$Cases=@('Touch','Menu','Edges')
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath "$PSScriptRoot\..").Path
$results=Join-Path $root "Saved\TouchReview"
$layouts=@{
    Phone='-ResX=1512 -ResY=698 -GardenApplePhone'
    Pad='-ResX=1200 -ResY=900 -GardenApplePad'
    Android='-ResX=1512 -ResY=698 -GardenTouch'
}
$checks=@{
    School='-GardenCheck -GardenSchoolCheck -SchoolFastCheck -RagwortRecovery'
    Touch='-GardenCheck -GardenTouchCheck -GardenRunCheck'
    Menu='-GardenMenuCheck -GardenUICheck'
    Edges='-GardenCheck -GardenTouchCheck -GardenEdgeCheck'
}
$markers=@{
    School=@('School completed and returned to the title')
    Touch=@('touch pan=1 zoom=1 safe=1','tile edge checks=20 misses=0','shop=1','canceled=1','accepted=1','inspect stays open=1','touch selected=1','keeper running')
    Menu=@('Verified disabled menu action 3002','Verified disabled menu action 3019','GardenMenuCheck reached gameplay')
    Edges=@('Tracing Screenshot "GuideLily"')
}
$failed=@()
foreach($case in $Cases) {
    foreach($device in $Devices) {
        $dest=Join-Path $results "$device-$case"
        New-Item -ItemType Directory -Path $dest -Force | Out-Null
        $log=Join-Path $dest "Run.log"
        $flags='"'+$root+'\SeedsAndSpores.uproject" -game -unattended -RenderOffscreen -windowed -ForceRes -NoSound -NoAsyncShaderCompile -nop4 -nosplash -GardenBudgetCheck '+$layouts[$device]+' '+$checks[$case]+' -abslog="'+$log+'"'
        if($case -eq 'School'){
            $flags+=' -saveddirsuffix=Apple'+$device
            if($device -ne 'Pad'){$flags+=' -PhoneLesson'}
        }
        $start=Get-Date
        $proc=Start-Process -FilePath $Editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
        if(!$proc.WaitForExit(435000)){throw "Timed out in $dest"}
        $output=Get-Content -LiteralPath $log -Raw
        $missing=@($markers[$case] | Where-Object { !$output.Contains($_) })
        $errors=@(Select-String -LiteralPath $log -Pattern 'Error:|Fatal error|Ensure condition failed')
        if($case -eq 'Edges' -and ([regex]::Matches($output,'Edge tap [^\r\n]+ order 1')).Count -ne 4){$missing+='four accepted placements'}
        if($proc.ExitCode -or $errors.Count -or $missing.Count){
            $failed+="$device-$case"
            Write-Warning "$device-$case exit $($proc.ExitCode) missing $missing"
            $errors | Select-Object -First 4 | ForEach-Object { Write-Warning $_.Line }
        } else { Write-Output "Passed $device-$case" }
        if($case -eq 'School'){continue}
        Get-ChildItem -LiteralPath "$root\Saved","$root\Saved\Screenshots\FieldGuide" -File -Filter '*.png' |
            Where-Object {$_.LastWriteTime -ge $start -and $_.Name -match '^(Mobile|Guide|MenuPhone|HeartPhone|UICheck|Opening)'} |
            Copy-Item -Destination $dest -Force
    }
}
if($failed.Count){throw "Inspect logs for $failed under $results"}
