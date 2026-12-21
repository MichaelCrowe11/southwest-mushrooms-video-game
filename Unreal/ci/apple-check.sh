#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
xcodebuild -version
xcrun --sdk iphoneos --show-sdk-version
sdk="$(xcrun --sdk iphoneos --show-sdk-path)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
for file in Tests/*.cpp; do
    name="$(basename "$file" .cpp)"
    echo "Testing $name on macOS"
    xcrun --sdk macosx clang++ -std=c++20 -Wall -Wextra -Werror "$file" -o "$work/$name"
    "$work/$name"
    echo "Compiling $name for iPhone device"
    xcrun --sdk iphoneos clang++ -std=c++20 -Wall -Wextra -Werror -isysroot "$sdk" \
      -target arm64-apple-ios17.0 -c "$file" -o "$work/$name.o"
    xcrun lipo "$work/$name.o" -verify_arch arm64
    xcrun otool -l "$work/$name.o" | grep -E 'platform +(IOS|iOS|2) *$'
done
python3 Tests/Packaging.py
python3 Tests/Studio.py
python3 Tools/export_strike.py | cmp - ../WebPreview/dist/strike.js
echo "Portable iOS C++ checks passed. The engine module still requires UnrealBuildTool."
# Confirm the device commands exist in this Xcode without requiring a USB device.
xcrun devicectl help device info details > "$work/details.txt"
xcrun devicectl help device install app > "$work/install.txt"
xcrun devicectl help device process launch > "$work/launch.txt"
for command in details install launch; do
    grep -q -- '--device' "$work/$command.txt"
done
echo "Xcode device command help verified. No connected iPhone used."

# Verify the release relay is reachable from the Apple runner without requesting a real transfer.
if [[ "${GITHUB_ACTIONS:-}" == "true" ]]; then
    /usr/bin/curl -sS -o /dev/null --max-time 12 -w 'Unpaired relay status (expect 404): %{http_code}\n' https://spore-run-handoff-59.yellow-block-3adc.workers.dev/unpaired || echo "Relay check unavailable"
fi
