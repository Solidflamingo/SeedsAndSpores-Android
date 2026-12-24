param([Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version,[string]$InputApk='../Builds/Android/SeedsAndSpores-arm64.apk')
$ErrorActionPreference='Stop'
$env:JAVA_HOME='A:\GardenSDK\jdk'
$bt='A:\GardenSDK\sdk\build-tools\36.0.0'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$out="../Builds/Android/SeedsAndSpores-$Version-Android.apk"
if(Test-Path $out){throw "Existing $out"}
$meta=& "$bt\aapt.exe" dump badging $InputApk|Select-Object -First 1
if(!$meta.Contains("versionName='$Version'") -or !$meta.Contains("name='com.seedsandspores.garden'")){throw "Input package mismatch"}
$key=& "$env:JAVA_HOME\bin\keytool.exe" -list -keystore "$HOME\.android\debug.keystore" -storepass android
if(!(($key -join '').Replace(':','').Contains('B3F716F8461372588346F492C682F5142F8958273582A1DFE6DFE1820B432563'))){throw 'Release key mismatch'}
@'
import zipfile as z,shutil,sys
with z.ZipFile(sys.argv[1]) as src,z.ZipFile('Saved/GardenRepack.zip','w') as dest:
 for item in sorted(src.infolist(),key=lambda i:(i.filename!='AndroidManifest.xml',i.filename)):
  info=z.ZipInfo(item.filename,(2025,1,1,0,0,0))
  info.compress_type=item.compress_type
  info.create_system=0
  info.external_attr=32
  with src.open(item) as a,dest.open(info,'w') as b:shutil.copyfileobj(a,b,1024*1024)
'@ | python - $InputApk
if($LASTEXITCODE){throw 'zip'}
& "$bt\zipalign.exe" -f -P 16 4 Saved/GardenRepack.zip Saved/GardenRepackAligned.apk
if($LASTEXITCODE){throw 'align'}
& "$bt\apksigner.bat" sign --ks "$HOME\.android\debug.keystore" --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --v1-signing-enabled true --v2-signing-enabled true --v3-signing-enabled true --v4-signing-enabled false --out $out Saved/GardenRepackAligned.apk
if($LASTEXITCODE){throw 'sign'}
& "$bt\apksigner.bat" verify --verbose --print-certs $out|Out-Host
if($LASTEXITCODE){throw 'verify'}
& "$bt\zipalign.exe" -c -P 16 4 $out
if($LASTEXITCODE){throw 'align'}
(Get-Item $out).Length
(Get-FileHash $out).Hash
