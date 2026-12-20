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
if [[ "$mode" != "compile" && "$mode" != "package" ]]; then
    echo "Unknown mode: $mode (expected compile or package)" >&2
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
for p in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.6" "/Applications/UE_5.6" "/Users/Shared/Epic Games/UE_5.6_SI"; do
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
if (v['MajorVersion'],v['MinorVersion'])!=(5,6):
    sys.exit('The installed Unreal version does not match Spore Run 5.6')
PY
python3 Launch.py --ue "$engine" --smoke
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
python3 - "$engine" "$root" "$dest" <<'PY'
import subprocess,sys
sys.path.insert(0,sys.argv[2])
from Tools.ios_package import command,verify
engine,root,dest=sys.argv[1],sys.argv[2],sys.argv[3]
project=root+'/SporeRun.uproject'
subprocess.run(command(engine,project,dest,config='Shipping',distribution=True),check=True,cwd=root)
package=verify(dest)
print('Verified package layout:',package)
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
cp "$ipa" "$out/SporeRun.ipa"
echo "UE_IPA_BUILT: $out/SporeRun.ipa"
ls -lh "$out/SporeRun.ipa"
shasum -a 256 "$out/SporeRun.ipa"
