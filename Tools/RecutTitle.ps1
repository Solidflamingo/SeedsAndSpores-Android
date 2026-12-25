# Recut the approved 24 fps Kling HD take offline with RIFE NCNN Vulkan 20221029.
# All temporary frames live on the project drive under Saved. The game needs no external tools.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Film,[Parameter(Mandatory)][string]$RifeFolder,
      [string]$FFmpeg='ffmpeg')
$ErrorActionPreference='Stop'
$hd=(Resolve-Path -LiteralPath $Film).Path
$ff=(Get-Command $FFmpeg -CommandType Application).Source
$rife=(Resolve-Path -LiteralPath $RifeFolder).Path
$root=Split-Path -Parent $PSScriptRoot
$job=Join-Path $root ('Saved/Recut-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $job|Out-Null
Push-Location -LiteralPath $job
try {
    New-Item -Force -ItemType Directory orig,finished |Out-Null
    & $ff -hide_banner -v error -i $hd -an -vf 'crop=1696:954:112:8,scale=1440:810:flags=lanczos' -start_number 0 -compression_level 1 -y orig/%04d.png
    if($LASTEXITCODE){throw 'source failed'}
    # The kick and confrontation use held poses on twos. Keep the clean key poses.
    # Process hard cuts separately. Close the last shot on the opening pose.
    $frames=@(@(12..56|Where-Object {$_%2 -eq 0}),@(57..126),@(135..215|Where-Object {$_%2 -eq 1}),(@(216..288)+@(12)))
    $counts=115,175,205,177
    $use=111,173,201,175
    $at=1
    for($k=0;$k -lt 4;$k++){
     New-Item -Force -ItemType Directory "input$k","output$k"|Out-Null
     $i=0
     foreach($num in $frames[$k]){
      $src="orig/{0:d4}.png" -f $num
      $dst="input$k/{0:d4}.png" -f ($i++)
      New-Item -ItemType HardLink -Path $dst -Target $src -Force | Out-Null
     }
     "Interpolating shot $k, $i sources $($counts[$k]) targets"
     & "$rife/rife-ncnn-vulkan.exe" -i "input$k" -o "output$k" -m "$rife/rife-v4.6" -n $counts[$k] -j 2:3:3 -f '%04d.png' *> "rife$k.log"
     Get-Content "rife$k.log" -Tail 5
     if($LASTEXITCODE){throw 'rife failed'}
     $imgs=Get-ChildItem "output$k" -Filter '*.png'|Sort-Object Name
     if($imgs.Count -ne $counts[$k]){throw 'wrong length'}
     foreach($img in ($imgs|Select-Object -First $use[$k])){
       $dst='finished/{0:d4}.png' -f ($at++)
       New-Item -ItemType HardLink -Path $dst -Target $img.FullName -Force|Out-Null
     }
    }
    & $ff -v error -framerate 60 -i 'finished/%04d.png' -q:v 2 -pix_fmt yuvj420p -y 'finished/%04d.jpg'
    if($LASTEXITCODE){throw 'jpeg failed'}
    & python "$PSScriptRoot/pack_lantern.py" "$job/finished"
    if($LASTEXITCODE){throw 'Pack check failed'}
} finally { Pop-Location }
