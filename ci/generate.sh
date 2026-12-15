set -euo pipefail
node --check dist/game.js
node --check dist/terrain-gpu.js
node test/play.cjs
command -v xcodegen >/dev/null || brew install xcodegen
if [[ -n "${PROJECT_BUILD_NUMBER:-}" ]]; then
  sed -i '' "s/CURRENT_PROJECT_VERSION: \"1\"/CURRENT_PROJECT_VERSION: \"$PROJECT_BUILD_NUMBER\"/" project.yml
fi
xcodegen generate
xcodebuild -list -project SporeRun.xcodeproj
