# Spore Run • Mother Network

Crowe Logic Studios · Development branch off Whisperfall

## Play the route

Start Free Roam, cross Whisperfall and defeat the Echo Warden in Lantern Grotto. Follow the glowing roots to the Heartseed, choose roots or homes, then press Pulse at the seed. A save that already contains the choice can use Skills → Lantern Grotto to return.

Each region has two memory shards, a seed and a return arch. Explore in either order within a region. Once both shards are yours, press Pulse at the seed. During playback, a tap skips to the choice. Pulse and Dash select the two answers. A second tap can skip the reaction. Press Pulse at the seed again to go on. The last seed returns to Dawn Refuge.

| Region | Action |
| --- | --- |
| Mycelial Depths | Stand still for two whistles and press Pulse. |
| Sporewood Canopy | Jump and Attack on the rise at the first bell and on the descent at the second. |
| Ashen Kingdom | Pulse to cool the ash, then dash through its center within three seconds. |
| Mother Network | Call, wait for the second beat and reply. The second root reverses the buttons. |

Skills opens travel, upgrades, lineage and graphics. On keyboard use K, up/down and Enter. On controller use left shoulder, D-pad and the bottom face button. In the new regions Travel also opens this screen. The original Map remains available in the basin and grotto. Return resumes the suspended campaign. Newly visited chambers are available on the next visit through Skills.

## Systems

- Dawn Refuge and Whisperfall share the basin. Four new compact 3D areas swap at portals. They use procedural geometry, free camera rotation and planar movement limits. This build has no seamless terrain streaming or authored collision on scenery.
- Discoveries and shards each award one skill point once. Mycelium grants Warden health and regeneration. Spore extends attack reach and powers charged bursts. Fruiting Body improves pace, dash recovery and glide endurance. Chestnut is the base courier. Blue Oyster glides longer. Lion's Mane starts with another Warden heart. These bonuses apply during exploration. Arcade scoring stays independent.
- The SporeJourneyV1 save adds RegionBits for eight shards and four visits, StoryBits for four two-bit choices, and SkillBits for ranks, lineage and graphics. A missing tier selects Standard. Saves resume at a travel destination, without resuming a half-finished choice. Do not downgrade a test save to a build that drops these fields.
- Performance, Standard and High vary weather particle counts, shadows and terrain detail. Rebuild the Trail material with BasinBake for pigment-dependent roughness. Motion drives separate glove and boot components. Cinematics use camera movement and subtitles. Skeletal animation, voice performance and performance measurements on a phone are outstanding.
- Services/SporeCloud contains a local Workers and D1 prototype with revision checks and opt-in saves. Commerce contains an isolated Swift package for store testing. Both are disconnected from game accounts. No live product, deployment, purchase requirement or save sync is enabled.
- The branch workflow runs portable Mac tests, arm64 iPhone compilation of test units, synthetic packaging and camera metadata checks, StoreKit tests and local service tests. The projected silhouette tests catch geometry drift on three original views. They do not assess lighting quality.

## Before distribution

Use matching editor cook and shipping binary commits. Run the real engine module and material bake on a compatible Unreal builder, then exercise fresh and existing saves on an iPhone. Record frame time, peak memory during portal transitions, camera clipping, audio after interruption, controller focus, touch safe areas and actual gameplay images on each tier. Separately validate Apple sandbox entitlements, session issuance and a staging D1 database before wiring either service. Keep release signing and TestFlight outside this branch workflow.
