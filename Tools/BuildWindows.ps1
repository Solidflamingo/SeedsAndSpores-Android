[CmdletBinding()]
param([Parameter(Mandatory)][ValidatePattern('^\d+\.\d+(\.\d+)?$')][string]$Version,
    [string]$Engine='A:\Epic Games\UE_5.8')
$ErrorActionPreference='Stop'
$project=Split-Path -Parent $PSScriptRoot
$tag=if($Version -in '1.7','1.14.0'){"v$Version-win64"}else{"v$Version"}
$commit=git -C $project rev-parse --verify "refs/tags/$tag^{commit}"
if($LASTEXITCODE){throw "Missing release tag $tag"}
$dir=Join-Path $env:LOCALAPPDATA "GardenWinBuild-$Version-$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory $dir | Out-Null
Write-Host "Building $commit in $dir"
git -C $project archive --format=tar -o "$dir\source.tar" $commit
if($LASTEXITCODE){throw 'Source export failed'}
tar -xf "$dir\source.tar" -C $dir
if($LASTEXITCODE){throw 'Source extraction failed'}
if((Get-Content "$dir\Config\DefaultEngine.ini") -notcontains "VersionDisplayName=$Version"){throw 'Incorrect version'}
& "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$dir\SeedsAndSpores.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -package -archive "-archivedirectory=$dir\Release" -nodebuginfo -utf8output -unattended
if($LASTEXITCODE){throw 'Win64 packaging failed'}
$dest=Join-Path (Split-Path -Parent $project) 'Builds\Windows'
New-Item -ItemType Directory -Path $dest -Force | Out-Null
$file=Join-Path $dest "SeedsAndSpores-$Version-Win64.zip"
if(Test-Path $file){throw "Archive already exists at $file"}
$win=Join-Path $dir 'Release\Windows'
if(!(Test-Path "$win\SeedsAndSpores.exe")){throw 'Missing executable'}
& 'C:\Program Files\7-Zip\7z.exe' a -tzip -mx=5 $file "$win\*"
if($LASTEXITCODE){throw 'Archive failed'}
& 'C:\Program Files\7-Zip\7z.exe' t $file
if($LASTEXITCODE){throw 'Archive check failed'}
Get-FileHash $file

