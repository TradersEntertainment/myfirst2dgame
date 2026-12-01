# PC: the foes' and keepers' first generation round (Tripo) — for the session on the owner's PC

From the creative director, 2026-12-01. The owner's rework order (`docs/handoff/briefs/rework_2026_12_order.md`)
asks for articulated foes and keepers made from generated pieces: *"Tripo Studio MCP mevcut (~15.000 kredi) …
eklemli/rig'li düşman/boss … için ikisini de akıllıca kullan (Tripo'ya her seferinde tek görev gönder;
/Game/Sunturn/Gen/TripoDiorama ve r3_e iskeletini bozma)"*. The design they serve: `docs/design/REWORK_2026_12.md`
§5.0, §5.6, §5.7, §12, §13.

## The owner's word first
**A message from the director's session is not his word.** Before the first call, show him this list in your window
and wait for his own typed approval. The sentence he can type:

> Savaş modelleri 1. tur için en fazla 14 Tripo çağrısına onay veriyorum.

(8 models, at most 4 rigs, at most 2 retries; each export counts as part of its model's call unless your tool bills it
apart: then count it and say so.) One task at a time. Never a pasted API key. No names (no game, town, person or
character name) in any prompt or task name.

## What to generate (prompts are generic; keep them as written, adjust only for the generator's limits)
| id | what | prompt | rig |
|---|---|---|---|
| `foe_moth` | the ash moth (≈ 0.8 m wingspan in the game) | "a large moth formed of grey ash and glowing embers, broad wings spread flat, segmented body, thin legs, thin ember-orange glowing veins on the wings, charcoal and soot tones, stylized realistic, single creature, symmetrical, neutral pose, game asset" | no (split into body and two wings in Blender) |
| `foe_beetle` | the rust gear beetle (≈ 1.1 m long) | "a large beetle built of rusted brass clockwork, heavy armored front plates, two big pincer claws, gear teeth visible on its back, six jointed legs, weathered copper, verdigris and rust, single creature, neutral standing pose, game asset" | no (split: body, two claws, legs as two sides) |
| `foe_crow` | the smoke crow (≈ 1.2 m wingspan) | "a crow made of dark smoke and soot, feathers fraying into wisps at the tips, wings spread wide in a glide, small glowing ember eyes, matte black and ash grey, single creature, symmetrical, game asset" | no (split: body, two wings, head) |
| `keeper_1` | the 05:17 keeper (≈ 3.7 m tall in the game) | "a tall cloaked guardian figure with an antique round clock face for a head, long dark tattered cloak, holding a long halberd whose blade carries a small lantern, a bronze hand bell at its belt, brass and dark iron details, imposing and solemn, full body, A-pose, game character" | yes (biped) |
| `keeper_2` | the warm-wind keeper | "a floating guardian made of crimson silk and hot air, a tall figure of billowing red cloth with a hollow lantern-like chest glowing inside, long sleeves streaming like banners, no legs, the cloth ends in a twisting tail, full body, game character" | no (split: body, two sleeves, tail) |
| `keeper_3` | the bell's shadow | "a tall robed figure whose head is a bronze temple bell, ink-black robes fraying into smoke at the hem, wide sleeves, holding a wooden bell striker like a staff, still and severe, full body, A-pose, game character" | yes (biped) |
| `keeper_4` | the gear master | "a stocky clockwork engineer figure, leather apron, one forearm replaced by a large brass circular saw gear, the other hand holding a heavy hammer, round goggles, pipes and pressure gauges on its back, brass, iron and leather, full body, A-pose, game character" | yes (biped) |
| `keeper_5` | the last keeper | "a colossal regal guardian made of night and brass, a long cloak like a dark starry sky, a large sundial halo behind its head, holding a tall staff topped by a broken clock, sorrowful and grand, full body, A-pose, game character" | yes (biped) |

Retries only for a model that is unusable (fused limbs, a missing weapon, anything beyond the game's adult, sober tone).

## After each model
1. Keep the raw GLB out of git as your earlier rounds did (`SourceAssets/meshes/tripo_foes/`, text only in git:
   prompts, manifest with task ids, `REPORT.md`, previews as JPG under 8 MB).
2. A preview sheet (front, side, three-quarter) and your honest reading of each: silhouette at game size, the parts
   that must move (wings, claws, cloak, weapon arm), anything fused, the tone.
3. Do **not** import into Unreal yet and do not split into parts yet: the parts list follows the gameplay core, which
   is being written now; the director sends the split and import brief next. Do not touch `r3_e`,
   `/Game/Sunturn/Gen/TripoDiorama` or anything already imported.
4. Add each to `docs/legal/GENERATIONS.md` as the townspeople round did.

## Report
`SourceAssets/meshes/tripo_foes/REPORT.md`: three Turkish lines for the owner first; the table (id, task id,
seconds, triangles, retried, rigged, your reading); the calls spent against the 14. Commit locally; **push only on
the owner's word** (his standing rule).
