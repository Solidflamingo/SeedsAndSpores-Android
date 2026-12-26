[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version,
    [string]$AppleHost = $env:SEEDS_IOS_HOST,
    [switch]$IOSOnly,
    [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $commit = git rev-parse --verify "refs/tags/v$Version^{commit}"
    if ($LASTEXITCODE) { throw "Missing local v$Version tag" }
    $tip = git rev-parse HEAD
    git diff --quiet $commit -- SeedsAndSpores.uproject Source Content Config
    if ($LASTEXITCODE) { throw "Game files differ from v$Version" }
    $extra = git ls-files --others --exclude-standard -- Source Config Content
    if ($LASTEXITCODE -or $extra) { throw "Check untracked game files before building" }
    $ini = Get-Content Config/DefaultEngine.ini
    if ($ini -notcontains "VersionDisplayName=$Version" -or $ini -notcontains "VersionInfo=$Version") {
        throw "Android and iOS must match v$Version"
    }
    Write-Host "Shared game revision v$Version $commit"
    if (!$IOSOnly -and !$CheckOnly) {
        & "$PSScriptRoot\BuildAndroid.ps1" -Texture Multi
        & "$PSScriptRoot\RepackGardenAndroid.ps1" -Version $Version
        & "$PSScriptRoot\BuildWindows.ps1" -Version $Version
    }
    if (!$AppleHost) { throw "iPhone build pending. SEEDS_IOS_HOST is unset. Resume with -IOSOnly." }
    if ($AppleHost -notmatch '^[a-zA-Z0-9_][a-zA-Z0-9_.@-]*$') { throw 'Use an SSH alias or user@host' }
    function Invoke-AppleBuildCommand([string]$Command) {
        & ssh -o BatchMode=yes -o ConnectTimeout=15 $AppleHost $Command
        if ($LASTEXITCODE) { throw "Apple build host command failed ($LASTEXITCODE)" }
    }
    Invoke-AppleBuildCommand 'test "$(uname -s)" = Darwin && xcrun --sdk iphoneos --show-sdk-version && xcrun --sdk iphoneos metal --version && python3 --version && git --version'
    if ($CheckOnly) { return }
    $job = "SeedsBuild-$Version-$([guid]::NewGuid().ToString('N'))"
    $name = "SeedsAndSpores-$Version-iOS-Unsigned.ipa"
    $destination = Join-Path (Split-Path -Parent $root) 'Builds\IOS'
    New-Item -ItemType Directory -Force -Path $destination | Out-Null
    $file = Join-Path $destination $name
    if (Test-Path -LiteralPath $file) { throw "Already exists at $file" }
    Write-Host "Remote workspace ~/$job"
    $commands = @(
        "git clone --depth 1 --branch main https://github.com/Solidflamingo/SeedsAndSpores-Android.git $job"
        "cd $job"
        ('test $(git rev-parse HEAD) = ' + $tip)
        "git fetch --depth 1 origin refs/tags/v$Version"
        ('test $(git rev-parse FETCH_HEAD^{commit}) = ' + $commit)
        "git diff --quiet $commit HEAD -- Source Config Content SeedsAndSpores.uproject"
        'bash Tools/BuildIOS.sh sideload'
    )
    Invoke-AppleBuildCommand ($commands -join ' && ')
    $remote = "$job/Saved/Apple/Build.*/Package/$name"
    $hash = Invoke-AppleBuildCommand "shasum -a 256 $remote"
    if ($hash -notmatch '^([a-fA-F0-9]{64})\s') { throw 'Missing IPA checksum' }
    $expected = $Matches[1]
    & scp -o BatchMode=yes ($AppleHost + ':' + $remote) "$file.partial"
    if ($LASTEXITCODE -or (Get-FileHash -LiteralPath "$file.partial").Hash -ne $expected) {
        throw 'iPhone package transfer or verification failed'
    }
    Move-Item -LiteralPath "$file.partial" -Destination $file
    Write-Host "Verified $file $expected. Personal signing and device testing are still required."
} finally {
    Pop-Location
}
