[CmdletBinding()]
param([Parameter(Mandatory)][ValidatePattern('^\d+\.\d+(\.\d+)?$')][string]$Version,
      [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$Notes)
$ErrorActionPreference='Stop'
$project=Split-Path -Parent $PSScriptRoot
$config=Join-Path $project 'Config/DefaultEngine.ini'
$log=Join-Path $project 'CHANGELOG.md'
$ini=Get-Content $config -Raw
$history=Get-Content $log -Raw
if($ini -notmatch '(?m)^VersionDisplayName=([\d.]+)\r?$' -or [version]$Version -le [version]$Matches[1]){throw 'Choose a newer version'}
if($ini -notmatch '(?m)^StoreVersion=(\d+)\r?$'){throw 'Missing Android version code'}
$code=1+[int]$Matches[1]
if(!$Notes.Trim() -or !$history.StartsWith('# Changelog') -or $history.Contains("## $Version`n")){throw 'Check changelog and notes'}
$ini=$ini -replace '(?m)^VersionDisplayName=[\d.]+',"VersionDisplayName=$Version" -replace '(?m)^StoreVersion=\d+',"StoreVersion=$code"
$history="# Changelog`n`n## $Version`n`nAndroid version code $code`n`n* $($Notes.Trim())`n`n"+$history.Substring(11).TrimStart()
[IO.File]::WriteAllText($config,$ini)
[IO.File]::WriteAllText($log,$history)
