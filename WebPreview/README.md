# Spore Run browser combat preview

[Play Copper Wash](https://spore-run-echo.yellow-block-3adc.workers.dev/playtest#strike) or [open the campaign menu](https://spore-run-echo.yellow-block-3adc.workers.dev/). Progress is local to this preview origin. This WebGL build is separate from the iOS bundle and the Unreal executable.

The preview serves the changed files in dist. A Cloudflare service binding named GAME points to the existing spore-run Worker for shared resources listed in shared.json, including the original artwork, Three.js modules and sound. The preview depends on those paths remaining available. No private keys or account configuration are needed to generate the module.

From WebPreview with Node 24 and Python 3.10 or later, run

    python3 ../Unreal/Tools/export_strike.py | cmp - dist/strike.js
    node tests/wild.mjs
    python3 build-preview.py > /tmp/preview.mjs
    node --check /tmp/preview.mjs

For the two combat tests, first make the original Three.js modules available in dist/vendor. They are served by the game under /vendor/three.module.min.js and /vendor/three.core.min.js. The corresponding license is /vendor/three-LICENSE.txt.

    node tests/echo.mjs
    node tests/strike.mjs

To check the controls, enter Copper Wash and press J three times for the full combo. Wait inside the marked blast zone until the dodge cue, press Shift, then press J when Echo Break is ready. On touchscreens the Dash button lights up, followed by Echo for one second. Test pause and resume during the countdown, missed dodges, clearing the fight and continuing into Sonoran Sunrise.
