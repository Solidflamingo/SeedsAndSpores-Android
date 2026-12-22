[CmdletBinding()]
param(
    [string]$Engine = 'A:\UEAndroid\UE_5.8',
    [string]$Tools = 'A:\GardenSDK',
    [ValidateSet("Multi","ASTC","ETC2")][string]$Texture = 'Multi',
    [switch]$ReuseCook,
    [switch]$VerifyOnly
)
$ErrorActionPreference='Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'SeedsAndSpores.uproject'
$Archive = Join-Path (Split-Path -Parent $Root) 'Builds\Android'
$Automation = Join-Path $Engine 'Engine\Build\BatchFiles\RunUAT.bat'
$env:JAVA_HOME = "$Tools\jdk"
$env:ANDROID_HOME = "$Tools\sdk"
$env:ANDROID_SDK_ROOT = $env:ANDROID_HOME
$env:NDKROOT = "$env:ANDROID_HOME\ndk\27.2.12479018"
$env:NDK_ROOT = $env:NDKROOT
$env:Path = "$env:JAVA_HOME\bin;$env:ANDROID_HOME\platform-tools;$env:Path"
$BuildTools = "$env:ANDROID_HOME\build-tools\36.0.0"
foreach ($Item in @($Project,$Automation,"$env:JAVA_HOME\bin\java.exe","$env:NDKROOT\source.properties","$BuildTools\aapt.exe","$env:ANDROID_HOME\platforms\android-36\android.jar","$Engine\Engine\Binaries\Android\UnrealGame.target")) {
    if (!(Test-Path -LiteralPath $Item)) {throw "Missing $Item"}
}
if ($VerifyOnly) {
    & $Automation Turnkey -command=VerifySdk -platform=Android "-project=$Project" -utf8output -unattended
    if ($LASTEXITCODE) {throw "Unreal SDK verification exited with $LASTEXITCODE"}
    # Turnkey's Android Studio prerequisite is checked separately from UBT's CLI toolchain.
    & "$env:JAVA_HOME\bin\java.exe" -version
    & "$env:NDKROOT\toolchains\llvm\prebuilt\windows-x86_64\bin\clang.exe" --version
    return
}
$CookAction = if ($ReuseCook) { '-skipcook' } else { '-cook' }
$Start = Get-Date
& $Automation BuildCookRun "-project=$Project" -noP4 -platform=Android "-cookflavor=$Texture" -clientconfig=Development -build $CookAction -stage -pak -package -archive "-archivedirectory=$Archive" -utf8output -unattended
if ($LASTEXITCODE) {throw "Packaging failed with exit code $LASTEXITCODE"}
$Apk = Get-ChildItem $Archive -File -Recurse -Filter *.apk | Where-Object { $_.Name -notmatch 'AFS' -and $_.LastWriteTime -ge $Start } | Sort-Object Length -Descending | Select-Object -First 1
if (!$Apk) {throw 'No new game APK in the archive'}
& "$BuildTools\apksigner.bat" verify --verbose $Apk.FullName
if ($LASTEXITCODE) {throw 'APK signature check failed'}
& "$BuildTools\aapt.exe" dump badging $Apk.FullName | Select-String 'package:|application-label:|sdkVersion:|targetSdkVersion:|native-code:'
if ($LASTEXITCODE) {throw 'APK manifest check failed'}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$Package = [IO.Compression.ZipFile]::OpenRead($Apk.FullName)
try {
    $Data = $Package.Entries | Where-Object { $_.FullName -like 'assets/*.obb*' -and $_.Length -gt 1MB }
    if (!$Data) { throw 'Expected embedded game data is missing' }
    $Data | Select-Object FullName,Length
} finally { $Package.Dispose() }
Get-FileHash $Apk.FullName -Algorithm SHA256 | Format-List

