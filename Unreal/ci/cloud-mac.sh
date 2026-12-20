#!/bin/bash
# Cloud Mac entry point for the native Unreal project. Never fall back to
# the Godot or web project.
#
# Usage:
#   bash ci/cloud-mac.sh           Compile check only (default). Fails with
#                                  UE_MISSING / exit 78 when no engine exists.
#   bash ci/cloud-mac.sh package   Full native iOS package: smoke test, then
#                                  BuildCookRun (Shipping, distribution) into
#                                  an IPA, verified for bundle id, device
#                                  platform, cooked data, signature and an
#                                  arm64 executable before it is reported.
set -euo pipefail
mode="${1:-compile}"
if [[ "$mode" != "compile" && "$mode" != "package" && "$mode" != "prepared" ]]; then
    echo "Unknown mode: $mode (expected compile, package or prepared)" >&2
    exit 64
fi
cd "$(dirname "$0")/.."
root="$PWD"
out="${CM_BUILD_DIR:-$PWD/..}/build/unreal"
mkdir -p "$out"
exec > >(tee "$out/check.log") 2>&1
echo "Cloud Mac, Apple toolchain and free disk space"
sw_vers
xcodebuild -version
xcrun --sdk iphoneos --show-sdk-version
df -h "$root" | tail -1
bash ci/apple-check.sh
engine=""
for p in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.9" "/Applications/UE_5.9" "/Users/Shared/Epic Games/UE_5.9_SI"; do
    if [[ -n "$p" && -f "$p/Engine/Build/BatchFiles/Mac/Build.sh" ]]; then
        engine="$p"
        break
    fi
done
if [[ -z "$engine" ]]; then
    # Also check nonstandard locations in the cloud image.
    script="$(find /Applications /Users/Shared "$HOME" /opt -type f -path '*/Engine/Build/BatchFiles/Mac/Build.sh' -print -quit 2>/dev/null || true)"
    if [[ -n "$script" ]]; then engine="${script%/Engine/Build/BatchFiles/Mac/Build.sh}"; fi
fi
if [[ -z "$engine" ]]; then
    echo "UE_MISSING: No Unreal Engine installation on this cloud Mac. No app was built."
    exit 78
fi
python3 - "$engine" <<'PY'
import json,sys,pathlib
v=json.loads((pathlib.Path(sys.argv[1])/'Engine/Build/Build.version').read_text())
if (v['MajorVersion'],v['MinorVersion'])!=(5,9):
    sys.exit('The installed Unreal version does not match Spore Run 5.9')
PY
echo "Unreal Engine version:"
python3 - "$engine" <<'PY'
import json,sys,pathlib
v=json.loads((pathlib.Path(sys.argv[1])/'Engine/Build/Build.version').read_text())
print(f"{v['MajorVersion']}.{v['MinorVersion']}.{v['PatchVersion']}")
PY
if [[ "$mode" != "compile" ]]; then
    if ! xcrun --sdk iphoneos --find metal >/dev/null 2>&1; then
        echo "UE_METAL_MISSING: Install the selected Xcode Metal Toolchain before packaging." >&2
        exit 78
    fi
    if ! command -v app-store-connect >/dev/null 2>&1; then
        echo "UE_ASC_MISSING: Codemagic App Store Connect CLI is required to verify the build number." >&2
        exit 78
    fi
fi
if [[ "$mode" == "prepared" ]]; then
    test -s "$root/Saved/Cooked/IOS/Engine/Content/Maps/Entry.umap"
    find "$root/Binaries/IOS" -name "SporeRun*.target" -size +0c -print -quit | grep -q .
else
    python3 Launch.py --ue "$engine" --smoke
fi
if [[ "$mode" == "compile" ]]; then
    "$engine/Engine/Build/BatchFiles/Mac/Build.sh" SporeRun IOS Development "-Project=$root/SporeRun.uproject" -WaitMutex
    echo "UE_IOS_COMPILED: iPhone target compiled. Compile mode does not sign or publish."
    exit 0
fi
# Package mode: cook, stage and archive a signed distribution IPA, then
# verify the artifact before claiming anything was built.
dest="$out/package"
if [[ -e "$dest" && -n "$(ls -A "$dest" 2>/dev/null)" ]]; then
    echo "Package directory $dest is not empty; refusing to overwrite." >&2
    exit 65
fi
mkdir -p "$dest"
python3 - "$engine/Engine" "$root" "$dest" "$mode" <<'PY'
import sys
sys.path.insert(0,sys.argv[2])
from Tools.ios_release import package
print('Verified package layout:', package(*sys.argv[1:4], prepared=sys.argv[4]=='prepared'))
PY
ipa="$(find "$dest" -name '*.ipa' -type f -print -quit)"
if [[ -z "$ipa" ]]; then
    echo "UE_PACKAGE_MISSING: BuildCookRun finished but no IPA was produced." >&2
    exit 70
fi
# Confirm the packaged executable is a native arm64 Mach-O and the
# signature verifies, before the IPA is reported as built.
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
unzip -q "$ipa" -d "$work/ipa"
app="$(find "$work/ipa/Payload" -maxdepth 1 -name '*.app' -type d -print -quit)"
exe="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$app/Info.plist")"
bundle="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$app/Info.plist")"
if [[ "$bundle" != "com.crowelogic.sporerun" ]]; then
    echo "UE_BUNDLE_MISMATCH: packaged bundle id is $bundle" >&2
    exit 71
fi
xcrun lipo "$app/$exe" -verify_arch arm64
codesign --verify --deep --strict "$app"
# Never rewrite the signed plist. Use the version actually produced by Unreal.
security cms -D -i "$app/embedded.mobileprovision" > "$work/profile.plist"
version="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$app/Info.plist")"
build="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleVersion' "$app/Info.plist")"
python3 - "$work/profile.plist" "$bundle" "$version" "$build" <<'PY'
import plistlib,re,sys
profile_path,bundle,version,build=sys.argv[1:]
with open(profile_path,'rb') as f:
    profile=plistlib.load(f)
entitlements=profile.get('Entitlements',{})
expected_ids={prefix+'.'+bundle for prefix in profile.get('ApplicationIdentifierPrefix',[])}
if (entitlements.get('application-identifier') not in expected_ids
    or entitlements.get('get-task-allow') is not False
    or profile.get('ProvisionedDevices') or profile.get('ProvisionsAllDevices')):
    sys.exit('UE_PROFILE_MISMATCH: expected explicit App Store provisioning for the packaged bundle')
for label,value in [('marketing version',version),('build number',build)]:
    if not re.fullmatch(r'[0-9]+(?:\.[0-9]+){0,2}',value):
        sys.exit('UE_BAD_VERSION: invalid '+label)
PY
# Read-only lookup with the existing integration. Suppress CLI stderr so
# unexpected provider diagnostics or credentials cannot enter the build log.
if ! latest="$(app-store-connect get-latest-testflight-build-number 6847863852 --platform IOS --pre-release-version "$version" 2>/dev/null)"; then
    echo "UE_ASC_LOOKUP_FAILED: Cannot verify latest build for this version with the existing App Store Connect integration." >&2
    exit 78
fi
python3 - "$build" "$latest" <<'PY'
import re,sys
def parse(value):
    if not re.fullmatch(r'[0-9]+(?:\.[0-9]+){0,2}',value):
        sys.exit('UE_ASC_VERSION_UNKNOWN: Build-number lookup must return an explicit numeric value')
    items=tuple(map(int,value.split('.')))
    return items+(0,)*(3-len(items))
build,latest=sys.argv[1:]
if parse(build)<=parse(latest):
    sys.exit(f'UE_BUILD_NUMBER_STALE: signed build {build} must exceed existing TestFlight build {latest}; increment before signing')
PY
echo "Verified signed iOS metadata: $bundle version $version build $build"
cp "$ipa" "$out/SporeRun.ipa"
echo "UE_IPA_BUILT: $out/SporeRun.ipa"
ls -lh "$out/SporeRun.ipa"
shasum -a 256 "$out/SporeRun.ipa"
