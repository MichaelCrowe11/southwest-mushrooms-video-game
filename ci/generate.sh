set -euo pipefail
node --check dist/game.js
node --check dist/terrain-gpu.js
node test/play.cjs
node --check dist/adventure.js
node test/adventure.cjs
command -v xcodegen >/dev/null || brew install xcodegen
if [[ -n "${PROJECT_BUILD_NUMBER:-}" ]]; then
  [[ "$PROJECT_BUILD_NUMBER" =~ ^[0-9]+$ ]] || { echo "Invalid build number"; exit 1; }
  sed -i '' -E "s/CURRENT_PROJECT_VERSION: \"[0-9]+\"/CURRENT_PROJECT_VERSION: \"$PROJECT_BUILD_NUMBER\"/" project.yml
fi
xcodegen generate
xcodebuild -list -project SporeRun.xcodeproj
