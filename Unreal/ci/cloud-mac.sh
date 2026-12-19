#!/bin/bash
# Manual cloud job. Never fall back to the Godot or web project.
set -euo pipefail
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
"$engine/Engine/Build/BatchFiles/Mac/Build.sh" SporeRun IOS Development "-Project=$root/SporeRun.uproject" -WaitMutex
echo "UE_IOS_COMPILED: iPhone target compiled. This workflow does not sign or publish."
