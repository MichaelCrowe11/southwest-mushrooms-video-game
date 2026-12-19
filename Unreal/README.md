# Spore Run | Unreal Engine 5.6

The native C++ campaign uses one HUD, a procedural scene and one local SaveGame slot. It starts at Sonoran Sunrise, follows Pip through The Silent Basin and Below the Pumps, then runs The Grow Room, Moonlight Market, Glow Caverns and Dust Devil Gorge before The Two Guardians. The web release remains at https://spore-run.yellow-block-3adc.workers.dev/ with independent browser saves.

## Build and verification

Use an installed UE 5.6 distribution, its supported C++ toolchain and Python 3.10+. Run from Unreal/ with UE_ROOT set to the directory containing Engine. Alternatively pass --ue with that directory.

    python3 Launch.py --smoke
    python3 Launch.py
    python3 Launch.py --archive ../SporeDesktop

The first command builds SporeRunEditor and checks for a first-tick marker in a fresh headless log. The second opens the game. The last repeats the headless check, runs BuildCookRun and checks for a binary and pak in a new archive. The project explicitly cooks the engine meshes loaded by path. Check the resulting game graphically before distribution. Verify the opening route, jump heights, camera, rescue decision, both guardians and a restart after a stage change.

## Streaming preview

Windows and Linux targets enable Pixel Streaming 2. On a GPU host with a compatible hardware encoder, run matching UE 5.6 Pixel Streaming Infrastructure with the streamer listener on localhost port 8888. Then run the following and open the signalling server's player page.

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

Press J or the top gamepad face button. Touch users can tap ATTACK on the right. Chain three presses to jab, cross and spin. Attack during a jump to slam or just after a dash for a hook. Strike a barrier as it reaches you, or hit a guardian during the open-eye window. E remains available for the ranged pulse. The Copper Wash prologue is currently exclusive to the web playtest.

Strike.h runs at 60 Hz. Run python3 Tools/export_strike.py to print its browser module. Check Tests/Strike.cpp, Tests/Campaign.cpp and Tests/Run.cpp with a C++20 compiler. These checks cover portable simulation only. The actor, camera, input and UI changes still need an Unreal Editor build and device test.
