[CmdletBinding()]
param([Parameter(Mandatory)][ValidatePattern('^\d+\.\d+(\.\d+)?$')][string]$Version)
$ErrorActionPreference='Stop'
$env:GCM_INTERACTIVE='Never'
$env:GIT_TERMINAL_PROMPT='0'
$gitAuth=("protocol=https`nhost=github.com`nusername=Solidflamingo`n`n"| git credential fill | ConvertFrom-StringData)
if(!$gitAuth.password){throw 'GitHub sign in required'}
$h=@{Authorization="Bearer $($gitAuth.password)";Accept='application/vnd.github+json';'User-Agent'='SeedsAndSpores-Releases'}
$api='https://api.github.com'
$me=Invoke-RestMethod "$api/user" -Headers $h
if($me.id -ne 82768525){throw 'Account mismatch'}
$name='SeedsAndSpores-Android'
$repo="$api/repos/$($me.login)/$name"

$project=Split-Path -Parent $PSScriptRoot
$file=Join-Path (Split-Path -Parent $project) 'Builds\Android\SeedsAndSpores-arm64.apk'
$metadata=& 'A:\GardenSDK\sdk\build-tools\36.0.0\aapt.exe' dump badging $file | Select-Object -First 1
if(!$metadata.Contains("versionName='$Version'") -or !$metadata.Contains("name='com.seedsandspores.garden'")){throw 'Incorrect APK'}
$sha=(Get-FileHash $file).Hash
function Assert-PrivateGarden {
    $remote=Invoke-RestMethod $repo -Headers $h
    if($remote.id -ne 1507130380 -or $remote.private -ne $true){throw 'Unexpected destination'}
}
Assert-PrivateGarden
$ini=Get-Content (Join-Path $project 'Config/DefaultEngine.ini') -Raw
if($ini -notmatch '(?m)^StoreVersion=(\d+)\r?$'){throw 'Missing version code'}
$code=$Matches[1]
if(($ini -split '\r?\n') -notcontains "VersionDisplayName=$Version" -or !$metadata.Contains("versionCode='$code'")){throw 'Android version mismatch'}
$history=Get-Content (Join-Path $project 'CHANGELOG.md') -Raw
$section=($history -split '(?m)^## ')[1]
if(!$section -or !($section -split '\r?\n')[0].Equals($Version)){throw 'Add a changelog entry for this version first'}
$Notes=$section.Substring($Version.Length).Trim()
if(!$Notes.StartsWith("Android version code $code`n") -and !$Notes.StartsWith("Android version code $code`r`n")){throw 'Changelog version code mismatch'}
if($Notes -notmatch '(?m)^\* \S'){throw 'Add release notes'}
$commit=git -C $project rev-parse HEAD
$main=Invoke-RestMethod "$repo/commits/main" -Headers $h
$changes=git -C $project status --porcelain
if($LASTEXITCODE -or $changes -or $commit -ne $main.sha){throw 'Commit and push the matching source and changelog first'}
$filename="SeedsAndSpores-$Version-arm64.apk"
$body=@{target_commitish=$commit;tag_name="v$Version";name="Seeds and Spores $Version for Android";draft=$true;body="Download **$filename** under Assets and install it over the previous build.`n`n$Notes`n`nSHA256`n`n$sha"}|ConvertTo-Json
$release=Invoke-RestMethod "$repo/releases" -Headers $h -Method Post -Body $body -ContentType 'application/json'
$release.id
$uri="https://uploads.github.com/repos/Solidflamingo/$name/releases/$($release.id)/assets?name=$filename"
$asset=Invoke-RestMethod $uri -Method Post -Headers $h -InFile $file -ContentType 'application/vnd.android.package-archive' -TimeoutSec 600
if($asset.state -ne 'uploaded' -or $asset.size -ne (Get-Item $file).Length -or $asset.digest -ne "sha256:$sha"){throw 'Check draft asset'}
Assert-PrivateGarden
$live=Invoke-RestMethod "$repo/releases/$($release.id)" -Headers $h -Method Patch -Body '{"draft":false,"make_latest":"true"}' -ContentType 'application/json'
$live.html_url
$live.assets|Format-List browser_download_url,size,digest

