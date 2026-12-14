set -euo pipefail
mkdir -p build
device=$(xcrun simctl list devices available -j | python3 -c '
import json,sys
devices=json.load(sys.stdin)["devices"]
phones=[d for r, group in devices.items() if "iOS" in r for d in group if d["name"].startswith("iPhone")]
if not phones: sys.exit("No iPhone runtime installed")
print(max(phones,key=lambda d:("Pro Max" in d["name"],d["name"]))["udid"])')
xcodebuild test -project SporeRun.xcodeproj -scheme SporeRun \
  -destination "platform=iOS Simulator,id=$device" \
  -parallel-testing-enabled NO -resultBundlePath build/SporeRun.xcresult \
  | tee build/test.log
xcrun xcresulttool export attachments --path build/SporeRun.xcresult --output-path build/screens
