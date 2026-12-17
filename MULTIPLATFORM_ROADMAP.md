# Spore Run — multiplatform release plan
## Scope
Keep iOS Build 3 intact. Current 2D adventure and arcade share dist/; Android packages the same offline content, with no ad, billing, or analytics SDK. The separate engine3d/ Godot feasibility slice is for a native 3D version; do not advertise console-quality assets, VR, or cinematics before they exist.
## Gates in order
1. iOS: audio on real device, adventure/arcade UI, exact version and internal TestFlight distribution. Upload only (no automatic external review) to avoid missing external beta contact declarations. Assign processed build to the existing internal group manually. Resolve world-map iOS accessibility test rather than disabling it.
2. Android: API 36 debug APK and unsigned release AAB CI, real Android device input/audio/offline/orientation and Android 16 edge-to-edge testing, adaptive icon, release signing stored privately, Play Console organization verification, data safety and policy testing track. No account enrollment or paid fees assumed.
3. Native 3D vertical slice: approved rigged fungal hero, authored environment, traversal, combat, save checkpoints and controller UI. Profile on reference mobile/desktop devices; aim 60 FPS where supported. Godot is an evaluation, not irreversible choice. Compare console port cost and XR before locking engine.
4. PC: Windows/Linux/Steam Deck exports, gamepad/fullscreen and performance QA, Steam page and demo; Steamworks registration and $100 product fee require owner authorization.
5. Meta: evaluate flat-screen Quest app vs separate immersive OpenXR experience. Headset comfort, controller interaction, frame pacing and Horizon Store review are separate gates. Do not represent a 2D Android build as VR.
6. Consoles: developer registration and approval for Xbox, PlayStation and Nintendo; NDA-protected SDKs and approved porting vendor or supported alternative engine. No console export or platform agreement is currently in place. Nintendo Switch 2 access subject to availability and approval.
7. Monetization: free arcade/intro, proposed one-time story unlock only after quality gate; StoreKit/Google Play Billing per storefront; restore purchases, sandbox verification, no cross-store entitlement promises. No price activated.
8. Public release: owner confirms legal/contact, privacy, ratings, rights, pricing and territories; external beta, store screenshots and trailer from actual game; no automatic public submission.
## Official references
- Google Play target API: https://developer.android.com/google/play/requirements/target-sdk
- Android local content: https://developer.android.com/develop/ui/views/layout/webapps/load-local-content
- Godot console support: https://docs.godotengine.org/en/4.5/tutorials/platform/consoles.html
- Meta: https://developers.meta.com/vr/discover/platforms/
- Steam: https://partner.steamgames.com/steamdirect/
- Xbox: https://developer.microsoft.com/en-us/games/
- PlayStation: https://partners.playstation.net/
- Nintendo: https://developer.nintendo.com/

## Current engineering iteration
Initial Godot world and relay completion smoke test passed. Android SDK tool setup was missing on CI; explicit SDK setup is now configured. Desktop export presets, controller combat and health/retry behavior added; automated tests and packages must pass before promotion.

## Native 3D pivot
Build 6 feedback confirms the 2D title does not meet the experience goal. Stop promoting 2D revisions as the main game. Native 3D connected world, physical movement/collision, third-person camera, interactive map, waypoint beacon, quest gating, XP and combat progression are the next private candidate. Temporary nonhuman procedural models are not approved art. iOS native export must pass before signed distribution; visual and device QA remain mandatory.
