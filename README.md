# Southwest Mushrooms • Spore Run

Play at [Southwest Mushrooms](https://southwestmushrooms.com/pages/spore-run). This branch contains the standalone Spore Run game and iPhone project. The earlier game remains on main. Do not merge this branch over it.

## Local development

Run `node test/play.cjs` from the repository root. For a browser preview run `python3 -m http.server 8000 --directory dist`. The two font licenses are in dist.

On a Mac with Xcode 26 or newer, Homebrew and Node, run `bash ci/generate.sh` then open SporeRun.xcodeproj. Select the SporeRun scheme and an iPhone simulator. The XcodeGen spec in project.yml is the source of truth. To run the UI suite use `bash ci/simulator.sh` in a clean checkout.

The app bundles dist as a folder resource. WKWebView loads only the local game and privacy page. Selected video and email links open externally. The Swift bridge handles impacts and pausing. Scores and cosmetic unlocks stay local. The browser and app have independent saves.

## Release

1. Select the spore-run branch in Codemagic. Run the simulator workflow first. Review the screenshot attachments and test on a physical iPhone for audio, haptics, rotation, interruptions, offline startup and saved progress after relaunch.
2. Check availability of com.crowelogic.sporerun in the correct Apple Developer team. Register it and create the App Store Connect app record. If the identifier changes, update project.yml and codemagic.yaml together.
3. In the Codemagic team, verify the integration alias crowe_app_store_connect, matching iOS distribution certificate and App Store provisioning profile. Keep all signing material in secure team storage. Restrict signed builds to trusted commits on this branch.
4. Manually start the signed TestFlight workflow. No push triggers are configured. Inspect the TestFlight build on a device and review the listing in APP_STORE.md before any submission to App Review. Confirm the build number is higher than previous uploads.

## Engine development candidate
This branch adds standalone branding and a five-chapter narrative campaign with local checkpoints. Arcade mode and existing artwork remain. Cinematics and full 3D rendering are not included. Run simulator and physical-device validation before any public deployment. See APP_STORE.md and ENGINE_DEVELOPMENT.md.

Browser visual QA: run the manual spore-run-browser Codemagic workflow. It captures story and gameplay in portrait and landscape using both WebGL2 and Canvas. The animated story interludes are live sprite animation, not rendered CGI films.

Story mode is now a separate free-movement 2D adventure prototype with rescue, relay puzzles, escort and boss combat. Arcade remains a runner. Build 3 is the previous TestFlight baseline; this candidate needs browser and iPhone validation.

## Multiplatform development
See MULTIPLATFORM_ROADMAP.md. Android now has a candidate offline WebView project targeting API 36, and engine3d/ contains a separate native Godot proof of concept. CI validates prototypes; no Android/PC/VR/console release is published. The iOS workflow uploads without automatic external beta review.

## Gameplay quality reset
Build 5 feedback: audio, controls and objectives not acceptable for commercial release. Candidate adds a separate native AVAudioPlayer path for iOS (original synthesized placeholder music, device hearing still must be confirmed), an analog thumbstick, distinct attack/dodge/interact, guarded rescues, defense waves, companion combat, guardian hunt and a two-phase boss. No promotion until regression tests and physical-device evaluation.

Navigation correction: world-map artwork is decorative, route buttons are always exposed in a single responsive selector. Native audio reports playback and output route state to the local QA snapshot; a positive playback state is not proof of audible output on hardware. Build 6 is a private evaluation candidate, not a public launch.
