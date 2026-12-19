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
    xcrun lipo -verify_arch arm64 "$work/$name.o"
    xcrun vtool -show-build "$work/$name.o" | grep -E 'platform +IOS$'
done
python3 Tests/Packaging.py
python3 Tools/export_strike.py | cmp - ../WebPreview/dist/strike.js
echo "Portable iOS C++ checks passed. The engine module still requires UnrealBuildTool."
