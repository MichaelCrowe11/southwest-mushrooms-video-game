# Spore Run | Silent Basin native prototype

This UE 5.6 C++ prototype lives alongside the existing clients. It has no dependency on a web view. The current release remains at https://swm-spore-run-phx.candid-kid-3015.chatgpt.site/understory .

## First desktop launch

Install Unreal Engine 5.6 with its matching C++ toolchain and Python 3.10+. From Unreal/ run one of these, substituting the installed engine root.

    py Launch.py --ue "C:\Program Files\Epic Games\UE_5.6"
    python3 Launch.py --ue "/Users/Shared/Epic Games/UE_5.6"
    python3 Launch.py --ue /opt/UnrealEngine

The script builds SporeRunEditor Development, then starts the project in game mode. Add --smoke for a headless startup check. The check requires the SPORE_BASIN_READY log marker. A graphical run is still necessary. No engine binaries, accounts or signing keys are included.

## Controls

WASD moves. Left and right arrows turn. Space jumps and holding it after finding Pip glides. Shift dashes. E counters or calls the crew. At the lake Shift selects the dive. Gamepad uses both sticks, bottom, right and left face buttons. Experimental touch input uses the lower left movement area, upper right for turning and the marked action zones.

Collect four lights, jumping through the third. Find Pip at the lake. After the camera orbits the reunion, choose a rescue route. Jump or dash through the Keeper's expanding waves, then counter within 520 cm. Quick counters heal. Calling the crew adds a second fight with alternating inward and outward waves. Diving starts a six-stop air race. Pulse after the ending to replay.

## Verification

    g++ -std=c++17 -Wall -Wextra -Werror Tests/Run.cpp -o /tmp/spore-test && /tmp/spore-test

This tests only the shared C++ simulation. The Unreal module has not yet been compiled or viewed. Inspect camera framing, touch layout, lighting and material color parameters in an engine run. The scene uses geometric stand-ins and a scripted camera with synthesized whistle cues. It needs final rigs, materials, collision, cinematics, music, voice, persistence, extended campaign and platform packaging. No Unreal iOS submission has been made. Existing Godot build scripts do not package this project.
