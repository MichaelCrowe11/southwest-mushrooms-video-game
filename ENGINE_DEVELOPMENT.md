# Spore Run engine development

This experimental branch is isolated from main, the existing spore-run release and Shopify. Do not publish or submit to the App Store until the visual and physical-device checks pass.

## Implemented
- WebGL 2 fragment-shader terrain projection using the original sand artwork, road textures, camera geometry and live game position.
- GPU path replaces the per-frame CPU road scanline loop; the remaining layers (characters, sky, scenery, effects and HUD) still use the existing Canvas 2D compositor. This is a hybrid prototype, not a complete 3D engine.
- Existing gameplay, route art, logo, characters, audio and controls are preserved.
- Canvas fallback for missing WebGL 2, context loss or initialization/texture failure. Add ?renderer=canvas to the preview URL for direct comparison.

## Acceptance checks before release
1. Run node test/play.cjs; verify all five routes, scoring, loss/retry and multi-touch behavior.
2. Serve dist locally and compare default against ?renderer=canvas, in portrait and landscape. Check the road curvature, shoulder colors, horizon, texture repeat, character alignment and jump collisions.
3. Record real frame times and memory on desktop Safari/Chrome and physical iPhone, comparing GPU vs Canvas; the extra compositor copy can offset GPU savings. Do not claim a performance improvement without measurement.
4. Exercise simulated WebGL context loss, browser background/foreground, resizing, and offline WKWebView startup. Confirm fallback remains playable.
5. Obtain the latest Dot graphics-engine source and the two cinematic films. Reconcile changes before merging any release branch.

## Art and story guardrails
The original cover and character art are the design bible. Preserve the nonhuman fungal facial anatomy and silhouettes; make other characters distinct by species and silhouette. Do not use human faces, frozen-frame gameplay, or generic replacement art. A full real-time 3D character and cinematic pipeline requires approved models, rigging, animation, environment assets and rendering tests. Story films should be continuous high-quality CGI sequences with original characters, not slideshows. No cinematic media has been added in this commit.
