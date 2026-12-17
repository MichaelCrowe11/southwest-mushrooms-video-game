#!/usr/bin/env bash
set -euo pipefail
root="$(pwd)"
ver=4.5.1
mkdir -p build/godot-ios engine3d/art
# Use the existing approved iOS icon, not a generated replacement.
icon="$(find ios -type f -iname '*.png' | grep -i 'AppIcon' | head -n1)"
test -n "$icon"
sips -s format png -z 1024 1024 "$icon" --out engine3d/art/app-icon.png
curl --fail --location --retry 3 "https://github.com/godotengine/godot-builds/releases/download/$ver-stable/Godot_v$ver-stable_macos.universal.zip" -o /tmp/spore-godot-mac.zip
unzip -oq /tmp/spore-godot-mac.zip -d /tmp/spore-godot-mac
godot="/tmp/spore-godot-mac/Godot.app/Contents/MacOS/Godot"
chmod +x "$godot"
curl --fail --location --retry 3 "https://github.com/godotengine/godot-builds/releases/download/$ver-stable/Godot_v$ver-stable_export_templates.tpz" -o /tmp/spore-templates.tpz
dest="$HOME/Library/Application Support/Godot/export_templates/$ver.stable"
mkdir -p "$dest"
unzip -jo /tmp/spore-templates.tpz 'templates/ios.zip' -d "$dest"
# Version remains 1.0.0 for private testing; unique build counter.
number="$((
  7 + 0
))"
if [[ -n "${PROJECT_BUILD_NUMBER:-}" ]]; then number="$PROJECT_BUILD_NUMBER"; fi
if [[ "$number" -lt 7 ]]; then number=7; fi
sed -i '' "s/^application\/version=\"7\"/application\/version=\"$number\"/" engine3d/export_presets.cfg
"$godot" --headless --path engine3d --editor --import --quit
"$godot" --headless --path engine3d --export-release iOS "$root/build/godot-ios/SporeRun.ipa"
test -d build/godot-ios/SporeRun.xcodeproj
xcodebuild -list -project build/godot-ios/SporeRun.xcodeproj
