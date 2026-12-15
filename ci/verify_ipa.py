"""Validate the exported binary before Apple publishing; addresses ITMS-90474."""
import plistlib
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as ipa:
    paths = [p for p in ipa.namelist()
             if p.startswith("Payload/") and p.endswith(".app/Info.plist")
             and p.count("/") == 2]
    assert len(paths) == 1, f"Expected one app plist, got {paths}"
    info = plistlib.loads(ipa.read(paths[0]))

required = {
    "UIInterfaceOrientationPortrait",
    "UIInterfaceOrientationPortraitUpsideDown",
    "UIInterfaceOrientationLandscapeLeft",
    "UIInterfaceOrientationLandscapeRight",
}
base = set(info.get("UISupportedInterfaceOrientations", []))
ipad = set(info.get("UISupportedInterfaceOrientations~ipad",
                    info.get("UISupportedInterfaceOrientations~iPad", list(base))))
assert required <= base, f"Missing base orientations: {required-base}"
assert required <= ipad, f"Missing iPad orientations: {required-ipad}"
assert info.get("CFBundleIdentifier") == "com.crowelogic.sporerun", "Incorrect bundle ID"
assert info.get("CFBundleShortVersionString") == "1.0.0", "Incorrect version"
assert int(info.get("CFBundleVersion", "0")) >= 2, "Build number must be at least 2"
assert info.get("UILaunchScreen") is not None or info.get("UILaunchStoryboardName"), "Missing launch screen"
print("Verified exported Info.plist:", info["CFBundleIdentifier"],
      info["CFBundleShortVersionString"], info["CFBundleVersion"],
      "device family", info.get("UIDeviceFamily"), "all orientations present")
