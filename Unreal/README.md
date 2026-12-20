# Spore Run | Unreal Engine 5.9

## Separate Unreal 5.9 iOS trial

This branch is based on the 5.6 project and does not change `spore-run-unreal`. The source reference is [Epic's 5.9.0 release](https://github.com/UnrealEngine/UnrealEngine/releases/tag/5.9.0-release), tag `5.9.0-release`, commit `3eff67728f3af055923319b71972e86b39cc77bd`. Download or use the engine only after the owner confirms the applicable [Unreal Engine EULA](https://www.unrealengine.com/eula). Do not put the engine, credentials, provisioning, or private distribution URLs in this game repository. Public source access does not provide a ready-to-run Mac build.

1. On a licensed Mac host, set `UE_ROOT` to an installed UE 5.9 engine with the Mac editor, iOS platform, UAT, and iOS support. On Codemagic select Xcode 26.6 and verify the iOS SDK and Metal toolchain. Epic recommends Xcode 26.1.1 and states 26.0 as the minimum for iOS on UE 5.9; this project's 26.6 compatibility is unverified.
2. Run `spore-run-unreal-iphone-compile-59` first, or `bash Unreal/ci/cloud-mac.sh compile` on the prepared Mac. This is unsigned: editor compile, first tick, then native iOS target. No successful completion can be inferred from the earlier portable check. Do not try a full cold engine build inside a free Mac run without verifying the available minutes, disk, and installed engine approach.
3. Only after that passes, run `spore-run-unreal-iphone-59` with the existing Apple integration. Codemagic uploads to App Store Connect but does not submit for beta review or App Store release. Verify the signed IPA and wait for the exact build to finish processing. In App Store Connect → Spore Run → TestFlight, add the processed build to the existing internal testing group, then verify that it is available to the intended tester. Do not select an external group or submit for review. The Codemagic `use-profiles` export option for marking a build internal-only is not assumed to apply to this Unreal UAT archive.

The native C++ campaign uses one HUD, a procedural scene and one local SaveGame slot. New players recover the whistle in Copper Wash. The route starts at Sonoran Sunrise, follows Pip through The Silent Basin and Below the Pumps, then runs The Grow Room, Moonlight Market, Glow Caverns and Dust Devil Gorge before The Two Guardians. The web release remains at https://spore-run.yellow-block-3adc.workers.dev/ with independent browser saves.

### Prepare the official source on a persistent Mac
If an authorized Mac does not already have an installed engine, run `bash Unreal/ci/bootstrap-59-mac.sh --preflight /path/to/existing/external/workspace`. That does not download anything. With owner EULA confirmation and sufficient capacity, run `UE_EULA_CONFIRMED=yes bash Unreal/ci/bootstrap-59-mac.sh --bootstrap-and-compile /path/to/existing/external/workspace`. The checkout lives outside this repo, pins Epic’s release commit, sets up Mac/iOS dependencies, and runs the unsigned real Unreal compile. It times out after four hours and preserves the checkout for later work. This path does not sign, publish, or cache engine binaries publicly.

Standard public GitHub Mac runners are free but [listed at 14 GB storage and 7 GB RAM](https://docs.github.com/en/actions/reference/runners/github-hosted-runners). The `Unreal 5.9 free Mac capacity check` workflow only measures these resources; its result is not an engine validation. The script’s 120 GiB/16 GiB floors are conservative project safeguards for an attempt to build from source, not Epic’s published requirements or a guarantee that a cold build will fit.

## Build and verification

Use an installed UE 5.9 distribution, its supported C++ toolchain and Python 3.10+. Run from Unreal/ with UE_ROOT set to the directory containing Engine. Alternatively pass --ue with that directory.

    python3 Launch.py --smoke
    python3 Launch.py
    python3 Launch.py --archive ../SporeDesktop

The first command builds SporeRunEditor and checks for a first-tick marker in a fresh headless log. The second opens the game. The last repeats the headless check, runs BuildCookRun and checks for a binary and pak in a new archive. The project explicitly cooks the engine meshes loaded by path. Check the resulting game graphically before distribution. Verify the opening route, jump heights, camera, rescue decision, both guardians and a restart after a stage change.

## Streaming preview

Windows and Linux targets enable Pixel Streaming 2. On a GPU host with a compatible hardware encoder, run matching UE 5.9 Pixel Streaming Infrastructure with the streamer listener on localhost port 8888. Then run the following and open the signalling server's player page.

    python3 Launch.py --stream

This starts an offscreen editor game at 1080p. The server and GPU are separate dependencies. Do not expose development listeners publicly. Each player needs an isolated game instance and save directory before multi-user deployment. Verify audio, touch and reconnect before routing traffic. The active Cloudflare Worker continues to serve the web version.

## Play

Space or E starts each stage. Steer with A/D through gold pickups and jump barriers. In the basin move with WASD, turn with arrows, jump with Space and dash with Shift. Hold jump to glide after finding Pip. E signals the crew, Shift chooses the dive. Evade shockwaves and press E within 520 cm when the eye opens. A fast counter heals. The dive has six air pockets and an 18 second limit. After the two guardians, replay retains discovered endings.

Gamepad uses both sticks and bottom, right and left face buttons. Touch uses lower left for movement, upper right for turning and lower right for jump, dash and pulse.

## Simulation tests

    for test in Tests/*.cpp; do
      g++ -std=c++20 -Wall -Wextra -Werror "$test" -o /tmp/spore-test && /tmp/spore-test || exit 1
    done

These tests run the rules without Unreal. They model checkpoint restores in memory. Actual disk saves, UE compilation, packaging, rendering and streaming require engine testing. The five runs currently share scenery with different pickup layouts, speeds and quotas. Character meshes are geometric stand-ins. The web films, cosmetics and iOS distribution are outside this build.

## Combat

Press J or the top gamepad face button. Touch users can tap ATTACK on the right. Chain three presses to jab, cross and spin. Attack during a jump to slam or just after a dash for a hook. Strike a barrier as it reaches you, or hit a guardian during the open-eye window. E remains available for the ranged pulse. In Copper Wash, Cinderhorn closes its shell at half health. Attack when the warning turns turquoise. Press Attack after the victory to save the whistle and continue to Sonoran Sunrise. Existing campaign saves bypass this introduction.

Strike.h runs at 60 Hz. Run python3 Tools/export_strike.py to print its browser module. Check Tests/Strike.cpp, Tests/Campaign.cpp and Tests/Run.cpp with a C++20 compiler. These checks cover portable simulation only. The actor, camera, input and UI changes still need an Unreal Editor build and device test.


## Development build for iPhone

Use a Mac with an installed Unreal Engine 5.9 including the iOS platform and a compatible Xcode, an Apple development identity and a registered device profile for com.crowelogic.sporerun. Set the Apple team in your local Xcode signing settings. Keep the signing assets outside this repository. The project uses the existing bundle ID, so install on a test device where replacing an older Spore Run build is safe. Browser and Unreal saves are independent.

    python3 Tests/Packaging.py
    python3 Launch.py --ue "/Users/Shared/Epic Games/UE_5.9" --ios ../SporeDevice

The launcher runs a macOS editor smoke test before cooking a Development package. It checks the device platform, executable, bundle, content container and signing file layout in a staged app or IPA. This structural check does not validate a signature or verify performance. Install with Xcode, inspect signing, and run a Metal frame capture on an iPhone. No App Store upload or Pixel Streaming server is involved.

The native landscape layout targets 60 fps with mobile forward rendering, one shadow cascade and a 2x base scale. Device profile overrides can change resolution. Check both landscape orientations, steering while attacking, the counter cue, save and relaunch, heat after ten minutes, frame pacing, safe areas, audio and app interruptions on hardware. The browser build uses a separate WebGL renderer and has its own graphics controls.

## Copper Wash timing

Cinderhorn marks the ground before a blast. Jump to clear it, attack during turquoise to counter, or dash from inside the mark in the last quarter second. A perfect dodge cancels pending swings. Press Attack again within one second to launch Echo Break, a four-damage lunge. Rapid taps during the jab can queue both the cross and the spin. The attack controller uses 60 Hz ticks, including when rendering at a different frame rate.

Tests/Echo.cpp covers the timing boundaries, escape distance, rapid inputs and audio sample levels. On device, check the short dodge chime, the shrinking timing bar, the attack label and the two-handed lunge, including one-handed dash then attack with the left stick held.

## Install and launch on a paired iPhone

Run this from Unreal on a Mac after setting up Unreal 5.9 with the iOS platform and Apple development signing for the registered phone. Unlock the phone, trust the Mac and enable Developer Mode. Use a test device where the current Spore Run app can be replaced. The existing bundle ID is shared. List devices, then use the desired device name or identifier in the second command.

    xcrun devicectl list devices
    python3 Launch.py --ios "../SporeDevice-$(date +%Y%m%d-%H%M%S)" --device "My iPhone"

The launcher looks for UE_ROOT or /Users/Shared/Epic Games/UE_5.9. Use --ue for another location. It checks device access before compiling, then tests editor startup, cooks the project, verifies the package layout, arm64 slice and code signature, installs, and requests launch. Xcode accepting a launch does not confirm that the first game frame rendered. Verify the Copper Wash opening on the phone. Omit --device to package only. No credentials or signing assets should be committed.

The hosted Mac workflow checks portable game code on macOS 26 for Mac and arm64 iPhoneOS. The engine steps run only if Unreal is installed. A green portable check alone does not produce an app.
