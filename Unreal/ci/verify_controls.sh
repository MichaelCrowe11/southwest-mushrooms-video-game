#!/bin/bash
set -euo pipefail
out="$CM_BUILD_DIR/build/unreal"
dest="$out/package"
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
