#!/bin/bash
# Build the current commit on a Mac. Signing stays in the local Xcode keychain.
set -euo pipefail
fail() { printf '%s\n' "$*" >&2; exit 1; }
[[ "$(uname -s)" == Darwin ]] || fail "Run on a Mac with Xcode and Unreal Engine 5.8."
mode="${1:-development}"
case "$mode" in
  development) flags=(-clientconfig=Development) ;;
  distribution) flags=(-clientconfig=Shipping -distribution) ;;
  sideload) flags=(-clientconfig=Shipping "-xcodebuildoptions=CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY=") ;;
  *) fail "Expected development, distribution or sideload." ;;
esac
cd "$(dirname "$0")/.."
root="$PWD"
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}/Engine"
uat="$engine/Build/BatchFiles/RunUAT.sh"
build="$engine/Build/BatchFiles/Mac/Build.sh"
[[ -f "$uat" && -f "$build" ]] || fail "Set UE_ROOT to the Unreal Engine 5.8 installation."
xcodebuild -version
sdk=$(xcrun --sdk iphoneos --show-sdk-version)
[[ "${sdk%%.*}" -ge 26 ]] || fail "Select Xcode with the iOS 26 SDK or newer."
xcrun --sdk iphoneos metal --version || fail "Install the Xcode Metal toolchain."
team=""
if [[ "$mode" == sideload ]]; then
    command -v python3 >/dev/null || fail "Install Python 3 to package the IPA."
else
    team="${APPLE_TEAM_ID:-}"
    [[ "$team" =~ ^[A-Z0-9]{10}$ ]] || fail "Set APPLE_TEAM_ID to your Xcode development team ID."
fi
bundle="${IOS_BUNDLE_ID:-com.seedsandspores.garden}"
[[ "$bundle" =~ ^[a-zA-Z0-9-]+(\.[a-zA-Z0-9-]+)+$ ]] || fail "Invalid IOS_BUNDLE_ID."
git diff --quiet HEAD -- || fail "Commit or set aside tracked edits first. This script builds HEAD."
commit=$(git rev-parse HEAD)
mkdir -p "$root/Saved/Apple"
out=$(mktemp -d "$root/Saved/Apple/Build.XXXXXXXX")
printf 'Building %s in %s\n' "$commit" "$out"
# Isolate both signing settings and generated Xcode files from the working tree.
src="$out/SourceTree"
mkdir -p "$src" "$out/Package"
git archive "$commit" SeedsAndSpores.uproject Config Source Content | tar -xf - -C "$src"
ini="$src/Config/DefaultEngine.ini"
version=$(awk -F= '/^VersionInfo=/{print $2;exit}' "$ini")
[[ -n "$version" ]] || fail "Missing iOS version."
awk -v b="$bundle" -v t="$team" '
  /^bUseAutomaticCodeSigning=/ && t == "" {print "bUseAutomaticCodeSigning=False"; next}
  /^BundleIdentifier=/ {print "BundleIdentifier=" b; next}
  {print}
  /^\[\/Script\/MacTargetPlatform.XcodeProjectSettings\]/ && t != "" {print "CodeSigningTeam=" t}
' "$ini" > "$ini.local"
mv "$ini.local" "$ini"
project="$src/SeedsAndSpores.uproject"
bash "$build" SeedsAndSporesEditor Mac Development "-Project=$project" -WaitMutex
# Distribution produces an Xcode archive. It never uploads the app.
archives="$HOME/Library/Developer/Xcode/Archives"
touch "$out/started"
# Apply to nested Xcode invocations too, including the device target built by UBT.
if [[ "$mode" == sideload ]]; then
    export XCODE_XCCONFIG_FILE="$out/TesterSigning.xcconfig"
    printf '%s\n' CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY= > "$XCODE_XCCONFIG_FILE"
fi
bash "$uat" BuildCookRun "-project=$project" -nop4 -unattended -utf8output \
  -platform=IOS "${flags[@]}" -build -cook -stage -pak -package \
  -archive "-archivedirectory=$out/Package"
search=("$out/Package" "$src")
if [[ "$mode" == distribution && -d "$archives" ]]; then search+=("$archives"); fi
plist=/usr/libexec/PlistBuddy
while IFS= read -r -d '' product; do
    app="$product"
    if [[ "$mode" == distribution ]]; then
        [[ "$app" == *.xcarchive/Products/Applications/*.app ]] || continue
        product="${app%/Products/Applications/*}"
    fi
    info="$app/Info.plist"
    [[ -f "$info" ]] || continue
    if [[ "$mode" == distribution && ! "$product" -nt "$out/started" ]]; then continue; fi
    [[ "$("$plist" -c 'Print :CFBundleIdentifier' "$info")" == "$bundle" ]] || continue
    [[ "$("$plist" -c 'Print :CFBundleShortVersionString' "$info")" == "$version" ]] || fail "Wrong app version."
    [[ "$("$plist" -c 'Print :DTPlatformName' "$info")" == iphoneos ]] || fail "Expected a device archive."
    binary="$app/$("$plist" -c 'Print :CFBundleExecutable' "$info")"
    xcrun lipo "$binary" -verify_arch arm64
    [[ -n "$(find "$app" -iname '*.pak' -size +0 -print -quit)" ]] || continue
    if [[ "$mode" == sideload ]]; then
        product="$out/Package/SeedsAndSpores-$version-iOS-Unsigned.ipa"
        python3 Tools/PackagePlaytestIPA.py "$app" "$product" "$bundle" "$version"
        printf 'Device signing is still required before installation.\n'
    else
        codesign --verify --deep --strict --verbose=2 "$app"
    fi
    printf '%s\n' "$product" > "$out/ProductPath.txt"
    printf 'Verified %s %s at %s\n' "$bundle" "$version" "$product"
    exit 0
done < <(find "${search[@]}" -name '*.app' -type d -prune -print0)
fail "No fresh matching $mode app. Check the UAT log and Xcode Organizer."
