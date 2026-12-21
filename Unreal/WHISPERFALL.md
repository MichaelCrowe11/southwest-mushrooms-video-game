# Spore Run • Whisperfall

This branch extends **Free Roam** with one connected valley, a passage to Lantern Grotto, and one optional story. Existing campaign checkpoints are preserved. An old save starts with no map discoveries.

## First trip

1. Skip the Crowe Logic Studios card with Jump. Choose Free Roam on the opening or chapter screen. Return restores the suspended chapter.
2. Open Map. Tap a marker or its row to track a site and close the map. Walk to Dawn Refuge and Saffron Crossing. Every newly visited landmark grants one amber. Pulse by Noa to spend two on cloud boots. Tap Jump again in the air to test them.
3. Pin Whisperfall. Walk to the mist and press Pulse. Follow the glowing roots to the Echo Warden. Dash through or jump over its expanding and closing rings. A clean dodge primes Echo. Attack to counter. Chain successive attacks for a spin and use Pulse at three charges. At half health the Warden opens with a faster closing ring.
4. Follow the roots to the seed. Watch Pip’s memory. Choose Pulse to feed the roots or Dash to light the homes. This choice is permanent for that save. Track the return arch and press Pulse to exit.
5. Check both outcomes using separate test saves. Checkpoint data includes map discoveries, boots, boss victory and the chosen ending. Changing maps does not consume a story checkpoint.

Keyboard controls include F for mode, M for map, up/down and Enter to select, Esc to close, WASD to move, left/right to turn, J to attack, E to use Pulse, Shift to dash, and Space to jump. On a controller use Start and View, the directional pad, face buttons and sticks.

## Verification

Run Tests/Whisperfall.cpp and Tests/Refuge.cpp as separate C++20 executables. Run python3 Tests/Studio.py on a full checkout. On a configured Mac, ci/apple-check.sh checks core logic and iPhoneOS compilation. The full workflow builds the executable and cooks content separately. It never submits a build. Pair only matching revisions for packaging. The older release pins cannot deploy this revision.

Check on a real iPhone before inviting testers. Verify the icon and startup card, title and chapter transitions, tap targets on both landscape rotations, interruption recovery, audio through silent mode and headphones, load hitches at the waterfall, sightlines around the arch, and GPU frame time during the second phase. Measure memory before and after several crossing loops. The cave mesh is created on first entry and reused. Artwork in the preview is rendered offline with the game models. Check final lighting on Metal.

## Assets

The press kit includes a separate four-second opening for trailers. In-game startup uses a shorter, skippable fade of the vector lockup. The developer name is Crowe Logic Studios. The game icon stays character-led. The old web asset filename now contains the studio symbol for backward compatibility. Legacy local save keys and the support email destination stay intact.
