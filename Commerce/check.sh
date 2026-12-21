#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -pedantic -Wall -Wextra -Werror -I Sources/SporeAccess/include \
   Sources/SporeAccess/SporeAccess.c Tests/Policy.c -o "$tmp/access"
"$tmp/access"
if command -v swift >/dev/null; then
    swift test --scratch-path "$tmp/swift"
    swift build -c release --scratch-path "$tmp/swift"
elif [[ "$(uname -s)" == Darwin ]]; then
    echo "Swift is required on Apple runners" >&2
    exit 1
else
    echo "Swift unavailable. Only the portable entitlement policy ran."
fi
