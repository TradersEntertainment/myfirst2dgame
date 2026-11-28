# PC round brief, feel lab pass K: the street stands behind the strip (the backdrop cards); the friends' zip again

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-28 by the pass K agent.
Background (read only when a step needs it): `docs/handoff/reports/feel_lab__K_final.md` (what changed and why),
`docs/handoff/briefs/feel_lab_pc_roundJ2.md` (round J-2: the same replays and the zip),
`docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md` (round M0-F2: how the friends' zip is made).
If round J-2 has not run yet, run this brief instead: it covers everything J-2's did (the digests did not change).

**Sahip için (Türkçe, önce bunu okuyun):**
1. Arkadaşınızın "arka plan kutu kutu, gönderdiğin resim gibi değil" sözü üzerine: üretilmiş parçalardan kurulan
   akşam sokağı artık oyunun içinde, şeridin arkasında duruyor (büyük, düz resim kartları olarak), şerit de akşama göre boyandı.
2. Yardımcı önce aktarma betiğini çalıştırıp oyunu derleyecek, kayıtları yeniden oynatacak, dört karede resmi bizim
   referans resimlerimizle karşılaştıracak, sonra arkadaşlar için zip'i yeniden hazırlayacak.
3. Sizden istenen: yeni zip hazır olunca bir tur oynayın ve tek cümle yazın: "arkadaki sokak gönderdiğin resim gibi mi?"

**Nothing below has run in the engine.** Changes: four new mesh assets (the cards), the setup package (the cards' own
content folder, a log line, a fallback material), the lab's portable code and `probe_feel.json`, and a few lines in
the shell (section 1, every one **unverified**). Linux: the lab's tests in five configurations, the setup tests against
the strict fake, the mock compile and the whole gate are green (the report, sections 6 and 7).

## 1. What is new

| File | |
|---|---|
| `SourceAssets/meshes/bkd/bkd_gurup_front_0..2.glb`, `bkd_gurup_far_0.glb` | the cards: one flat quad each (21.5 / 32.25 / 22.25 x 15.5 m at z 2.5; 221 x 154.7 m at z 200), slot `emit_card` (base colour black, emissive = the picture, `KHR_materials_specular` 0; the house row cut out by its alpha, MASK) |
| `Content/Python/sunturn_setup/config.py`, `importer.py`, `manifest.py` | set `bkd` imports into **`/Game/Sunturn/Gen/Backdrops/<id>/`** (not `Meshes`) |
| `Content/Python/sunturn_setup/cards.py` (new) | after each card's import one log line; the fallback switch `use_unlit_cards()` / `use_imported_cards()` |
| `Content/Python/sunturn_setup/materials.py` | a third enhancement `card` = `M_Sunturn_Card` (unlit, masked; Picture x EmissiveFactor x EmissiveStrength) |
| `Shell/SunturnProbeDemo.cpp`, `SunturnProbe.h`, `SunturnAssetLibrary.h`, `SunturnDirector.cpp` (**unverified**) | the cards join the statics with their nits; a missing card is skipped with one line; the HUD's words in cream on the picture |
| `Shell/Demo/st_feel_lab.h/.cpp` | reads the `backdrop` list and `goal_end_hour`; the goal's end slides 18.3 -> 20.6 |
| `Content/Sunturn/Data/probe_feel.json` | `start_hour` 18.3, `goal_end_hour` 20.6, `backdrop` (4 cards with their nits), the strip in dusk tints, no pale ground plane |

## 2. Pull, import, build
1. Close the editor. Pull.
2. **The import.** Open the editor once (`Sunturn.uproject`): the setup starts by itself (`init_unreal.py`), or in the
   Output Log's Python console: `import sunturn_setup; sunturn_setup.run()`. Wait for the summary line. In
   `Saved/Logs/SunturnSetup.log` expect, among the usual lines:
   - `found ... meshes` with **4 more** than last time, and `4 to import` (or more if other assets changed);
   - one line per card: `backdrop card bkd_gurup_front_0: 2 textures (...), material emit_card (parent ...); wanted
     compression TC_BC7 (PC helper: confirm, not set by the setup)` (front cards: 2 textures, since Epic's importer
     makes a second texture for one image used as base colour and emissive; far card: 1). Copy the four lines and the
     parent material path into the report;
   - `bkd_gurup_*: imported as /Game/Sunturn/Gen/Backdrops/bkd_gurup_*/...`;
   - `enhancement card built: /Game/Sunturn/Gen/Materials/M_Sunturn_Card.M_Sunturn_Card`; the manifest line now says
     `3 of 8 enhancements built`.
   If an enhancement or card failed, copy the error lines; go on (the game never fails on a card).
3. **The texture setting (confirm by hand).** Open `bkd_gurup_far_0`'s texture in the editor: report its Compression
   Settings, sRGB, Mip Gen Settings, size. The setup does not set compression (the enum is not in the facts yet). If
   step 5 shows banding in the sky, set **Compression Settings = BC7** (`TextureCompressionSettings.TC_BC7`) on every
   texture under `/Game/Sunturn/Gen/Backdrops` (select them, Asset Actions > Bulk Edit via Property Matrix), save, and
   report the exact Python enum name you saw (so the next round adds it to `docs/ue_api_facts.json` and the setup does it).
   A re-import of a changed card undoes it.
4. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**. Report every error and warning (text, file, line); fix a
   compile error only with the smallest change and report it as a diff. The likeliest places: `PlaceFeelBackdrop`
   (`SunturnProbeDemo.cpp`) and the `HasManifestMesh` line (`SunturnAssetLibrary.h`).

## 3. The replays (the digests did not move)
Exactly as round J-2, section 3 (runs (a)-(f) and the garden's keys regression), with the same expected lines:
A ends `digest 687493cdf1204f21 expected 687493cdf1204f21 RESULT OK`; B `events 95/95 matched, digest e8476e68a6db4556
expected e8476e68a6db4556 RESULT OK`; goal `events 50/50 matched`, `digest 34c1bfed92fb8254 expected 34c1bfed92fb8254
RESULT OK`; the marks as listed there. The cards are presentation only; a mismatch here is a real fault: report the
first bad mark, fix nothing. Also copy from `Sunturn.log` the line `feel lab: 4 backdrop cards behind the strip, 0
skipped (goal end hour 20.60)` and every `slot emission: bkd_gurup_* slot 0 'emit_card' ... EmissiveStrength 0.50
(material ...)` line (four). A `has no slot 'emit_card'` warning means the importer renamed the slot: report it.

## 4. `Hisset.bat`: four stills against the references
`Sunturn\Hisset.bat` (zone 2). Walk her to x = 35, 54, 62 and 70 (F1 shows x; for 35 use `Hisset.bat A` and walk east
onto the 1.2 m ledge) and take a 1920x1080 still at each (stand still 2 s so the camera settles), into
`docs/handoff/pc_runs/<date>/feel_lab_roundK/street_<x>.jpg`. Compare each with
`previews/feel_lab/street_behind_<x>.jpg` (our reference: the cards at the picture's own values; the strip's shapes
only sketched, the engine lights them) and answer per still, one line each:
- the same houses behind her at the same place (the blue door and the lantern at 54, the baker's stair at 60-62,
  the grocer BAKKAL near 66-68)?
- the right height (the house fronts' feet level with the back edge of the lane)? **no gap** between the lane and
  the houses' feet (no sky, no black, no pale stripe)?
- **banding** in the sky or the dark walls (steps instead of a smooth gradient)? (then step 2.3's BC7)
- the picture **neither blown out nor dim** compared with the reference. If it is, tune the four cards' `nits` in
  `Content/Sunturn/Data/probe_feel.json` (`"backdrop"`, start 0.5; front and far separately), press **F5**, repeat,
  and report the values you settled on (they go back into `feel_tool` here). Fog: the far card stands 200 m away; if
  the engine's fog greys it out, say so (raise its nits a little; do not touch the fog).
- the lab's posts, bollards, bells and signs readable against the picture? The words top-left readable (cream)?
- the cut-out edges of the house row: clean, or a dark / bright fringe? the cards black or flat grey anywhere?
Then the frame rate with the cards (F1, `stat fps` for 10 s standing at 54): report it with round J-2's.

**If the cards show black, or lit grey instead of the picture** (the picture's own light did not come through Epic's
importer), switch to the fallback without a new build: in the editor's Python console
`import sunturn_setup.cards as c; c.use_unlit_cards()` -> expect `backdrop cards: 4 switched to M_Sunturn_Card`;
close the editor, start `Hisset.bat` again and redo the stills. Report which material you shipped with. (Back:
`c.use_imported_cards()`.)

## 5. The friends' zip again, as round M0-F2 did it, with ONE difference
Follow `docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md`, steps 3 to 7 (the two NNE plugins stay disabled):
1. Move `Content/Sunturn/Gen/Meshes` and the 11 `mus_*.uasset` out of Content (count both sides: 349 and 11 last
   time). **Leave `Content/Sunturn/Gen/Backdrops` in place** (the cards; also leave `Gen/Materials`, `Gen/Audio`
   as before). Count the files in `Gen/Backdrops` and report the number (expected about 4 meshes, 4 material
   instances, 7 textures, plus 4 `MI_*_Card` if you used the fallback).
2. `Paketle.bat arkadas` -> BASARILI, 0 errors, 0 warnings (report the cook, stage and BuildCookRun times).
3. Move them back (count again).
4. **The proof table** from the container listings (as M0-F2): `mus_` 0, `/Game/Characters` and `Characters/` 0,
   `Mannequin` 0, `T_UE_Logo` 0, `Gen/Exp` 0, `Gen/Meshes` 0, `Plugins/NNE` 0, `onnxruntime*` / `DirectML*` 0, and
   **new rows: `Gen/Backdrops/bkd_gurup_` > 0 (report the count: every card's mesh, material and textures),
   `M_Sunturn_Card` 1**, `/InterchangeAssets/gltf` > 0 (the cards' parent materials, pulled in by reference). Check
   that `probe_feel.json` and `gen_manifest.json` (with the four `bkd_gurup_*` entries) are in the loose data files.
5. **Smoke test:** extract into a fresh folder, start with no arguments: the lab opens in zone 2 at dusk with the
   street behind her and `Lambalar 2 / 6 · Lamps 2 / 6` in cream under the title; Space jumps, J strikes; Esc quits.
   `OKU_BENI.txt` / `THIRD_PARTY.txt` as M0-F2. Delete the test folder afterwards.
6. Report **the new zip's full path and its size** (MB and bytes; expect it about 25-60 MB larger than J-2's) and the
   build id in its name.
7. **Rename every older zip** in `Saved\Builds\` to `GONDERME_<its old name>`.

## 6. The report
`docs/handoff/pc_runs/<date>/feel_lab_roundK/REPORT.md`: **three Turkish lines for the owner first** (the zip to send
with its full path and size; whether the build, the import and the replays were clean; what the owner should look at:
the street behind her), then the import lines (2.2), the texture settings (2.3), the build card, the replays, the four
stills with their verdicts and the nits you settled on, the frame rate, which card material shipped, the zip steps
with the proof table, and every deviation from this brief.
