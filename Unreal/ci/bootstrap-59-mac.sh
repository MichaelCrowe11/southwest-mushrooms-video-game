#!/bin/bash
# Prepare the pinned Epic source checkout on an authorized, persistent Mac.
# No engine files are written into the game repository or published.
set -euo pipefail
remote=https://github.com/UnrealEngine/UnrealEngine.git
tag=5.9.0-release
commit=3eff67728f3af055923319b71972e86b39cc77bd
mode="${1:---preflight}"
base="${2:-$HOME/ue-builds}"
scope="$(cd "$(dirname "$0")/../.." && pwd -P)"
if [[ "$mode" != "--preflight" && "$mode" != "--bootstrap-and-compile" ]]; then
    echo "Usage: $0 --preflight|--bootstrap-and-compile [existing external directory]" >&2
    exit 64
fi
if [[ "$(uname -s)" != "Darwin" || "$(uname -m)" != "arm64" ]]; then
    echo "UE_HOST_UNSUPPORTED: This bootstrap expects an Apple Silicon Mac." >&2
    exit 78
fi
host_dir="$base"
while [[ ! -d "$host_dir" ]]; do
    previous="$host_dir"
    host_dir="$(dirname "$host_dir")"
    [[ "$host_dir" != "$previous" ]] || exit 78
done
free_kib="$(df -Pk "$host_dir" | awk 'NR==2 {print $4}')"
ram_bytes="$(sysctl -n hw.memsize)"
printf 'Apple Silicon preflight: %s GiB free, %s GiB RAM\n' "$((free_kib/1048576))" "$((ram_bytes/1073741824))"
xcodebuild -version
sdk="$(xcrun --sdk iphoneos --show-sdk-version)"
printf 'iPhoneOS SDK %s\n' "$sdk"
# Conservative project screening floors, not Epic requirements or a size estimate.
if (( free_kib < 125829120 || ram_bytes < 17179869184 )); then
    echo "UE_HOST_CAPACITY: Require at least 120 GiB free and 16 GiB RAM for a cold source attempt." >&2
    exit 78
fi
xcode_line="$(xcodebuild -version | sed -n '1p')"
if ! [[ "$xcode_line" =~ ^Xcode\ ([0-9]+)(\.|$) ]]; then
    echo "UE_SDK_UNSUPPORTED: could not read the selected Xcode version." >&2
    exit 78
fi
xcode_major="${BASH_REMATCH[1]}"
sdk_major="${sdk%%.*}"
if ! [[ "$sdk_major" =~ ^[0-9]+$ ]] || (( xcode_major < 26 || sdk_major < 26 )); then
    echo "UE_SDK_UNSUPPORTED: Xcode 26+ and iOS SDK 26+ required." >&2
    exit 78
fi
if ! xcrun --sdk iphoneos --find metal >/dev/null 2>&1; then
    echo "UE_METAL_MISSING: Add the Xcode Metal Toolchain." >&2
    exit 78
fi
if [[ "$mode" == "--preflight" ]]; then exit 0; fi
# Consent is a run-time prerequisite. Do not acquire an engine from a CI push.
if [[ "${UE_EULA_CONFIRMED:-}" != "yes" ]]; then
    echo "UE_EULA_CONFIRMATION_REQUIRED: Set UE_EULA_CONFIRMED=yes only with owner authorization." >&2
    exit 78
fi
[[ -d "$base" ]] || { echo "Create a persistent external directory first." >&2; exit 78; }
base="$(cd "$base" && pwd -P)"
case "$base/" in "$scope/"*) echo "Engine directory must be outside the game repository." >&2; exit 78;; esac
engine="$base/UE-$tag"
[[ ! -L "$engine" ]] || { echo "Engine checkout cannot be a symlink." >&2; exit 78; }
# Apply one deadline to network fetch, setup and compile, preserving the checkout.
python3 - "$engine" "$remote" "$tag" "$commit" "$scope" <<'PY'
import os, pathlib, signal, subprocess, sys, time
engine, remote, tag, commit, scope=sys.argv[1:]
engine=pathlib.Path(engine)
deadline=time.monotonic()+240*60
def run(args, cwd=None, env=None):
    with subprocess.Popen(args,cwd=cwd,env=env,start_new_session=True) as p:
        try:
            status=p.wait(timeout=max(deadline-time.monotonic(),0))
        except subprocess.TimeoutExpired:
            os.killpg(p.pid,signal.SIGTERM)
            try: p.wait(timeout=15)
            except subprocess.TimeoutExpired:
                os.killpg(p.pid,signal.SIGKILL)
                p.wait()
            sys.exit("UE_BOOTSTRAP_TIMEOUT: stopped after a four-hour total budget; checkout retained.")
        if status: raise subprocess.CalledProcessError(status,args)
def git(*args):
    return subprocess.check_output(["git","-C",str(engine),*args],text=True,timeout=20).strip()
if not engine.exists():
    engine.mkdir()
    run(["git","init",str(engine)])
    run(["git","remote","add","origin",remote],cwd=engine)
if git("remote","get-url","origin") != remote:
    sys.exit("UE_SOURCE_MISMATCH: refusing a checkout with an unexpected origin.")
head=subprocess.run(["git","-C",str(engine),"rev-parse","--verify","HEAD"],text=True,capture_output=True,timeout=20)
if head.returncode:
    run(["git","fetch","--depth=1","origin","refs/tags/"+tag],cwd=engine)
    if git("rev-parse","FETCH_HEAD^{commit}") != commit:
        sys.exit("UE_SOURCE_MISMATCH: release tag does not match the expected commit.")
    run(["git","checkout","--detach",commit],cwd=engine)
elif head.stdout.strip()!=commit:
    sys.exit("UE_SOURCE_MISMATCH: checkout does not match pinned release; use a separate directory.")
if git("status","--porcelain","--untracked-files=no"):
    sys.exit("UE_SOURCE_MODIFIED: refusing to overwrite modifications to tracked engine files.")
marker=engine/".spore-mac-ios-setup-5.9.0-v1"
if not marker.is_file():
    run(["bash","Setup.sh","--force","--include=IOS","--exclude=Win32","--exclude=Win64",
         "--exclude=WinArm64","--exclude=Linux","--exclude=LinuxArm64","--exclude=Android",
         "--exclude=TVOS","--exclude=VisionOS"],cwd=engine)
    marker.touch()
run(["bash","Unreal/ci/cloud-mac.sh","compile"],cwd=scope,env={**os.environ,"UE_ROOT":str(engine)})
PY
