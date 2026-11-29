# PC round brief, feel lab pass S (stage 1): the strip wears the street's stone

From the creative director, 2026-11-29. Read first: `docs/handoff/briefs/pc_silent_path.md` (binding: no key, no
window), `docs/handoff/briefs/feel_lab_pc_roundK.md` (the cards' import and the zip; this round repeats it with more
cards), `docs/handoff/reports/feel_lab__S1_final.md` (what changed).

## 0. Sahip için (üç satır)
1. Şeridin ön yüzleri artık kutu değil: sokağın kendi taş duvarı (moloz taş, kesme taş payandalar, eski sıva, su
   ağızları, demir halkalar, kökler) ve üstünde bordür taşı, evlerle aynı akşam ışığında boyanmış 18 resim kartı olarak.
2. Yardımcı bunları PC'de içeri alacak, oyunu sessizce açıp beş yerde fotoğraf çekecek, bizim resimlerimizle yan yana
   koyacak ve kartların parlaklığını evlerin sırasına göre ayarlayacak; sonra arkadaşlar için zip'i yeniden hazırlayacak.
3. Sizden istenen: yeni zip gelince bir tur oynayın ve tek cümle yazın: "ayağının altındaki taş, arkadaki sokakla bir mi?"

## 1. What changed (all unverified in the engine)
| file | what |
|---|---|
| `Sunturn/SourceAssets/meshes/bkd/bkd_serit_0..17.glb` (+ `.asset.json`) | 18 new cards, same kind as round K's (set `bkd`, profile `backdrop`, slot `emit_card`), **opaque** (emissive texture only, like the far card), single-sided, one JPEG each (12 to 2032 px wide) |
| `Content/Sunturn/Data/assets.json` | the 18 `bkd_serit_*` entries |
| `Content/Sunturn/Data/probe_feel.json` | `backdrop` now 22 cards (4 street + 18 strip), far to near; the strip cards stand 1 cm in front of the blocks' front faces (z -0.81), the cut in the lane's back at z 0.59; all nits 1.1; the lane's top tint `#313D44` -> `#49555F` (the kerb's stone seen from above) |
No C++ and no setup code changed: the cards take round K's path (`PlaceFeelBackdrop`, `Gen/Backdrops`).

## 2. Pull, import, build
1. Close the editor. Pull.
2. **The import**, as round K section 2.2. In `Saved/Logs/SunturnSetup.log` expect: `found ... meshes` with **18 more**
   than last time and `18 to import` (or more if other assets changed); **one line per new card**:
   `backdrop card bkd_serit_<n>: 1 textures (...), material emit_card (parent ...)` (one texture each: the strip cards
   are opaque, like `bkd_gurup_far_0`); `bkd_serit_*: imported as /Game/Sunturn/Gen/Backdrops/bkd_serit_*/...`. Copy
   the 18 lines (or their count and the first and last) and the parent material path. A failed card: copy its error, go on.
3. The texture setting as round K 2.3 (whatever you settled then, apply to the `bkd_serit_*` textures too; report it).
4. `Sunturn\Derle.bat`: expected 0 errors, 0 warnings (no C++ changed; a build is only needed if the editor asks).

## 3. The replays (nothing of the game moved)
As round K section 3: A `digest 687493cdf1204f21 ... RESULT OK`, B `events 95/95 matched, digest e8476e68a6db4556 ...
RESULT OK`, goal `events 50/50 matched`, `digest 34c1bfed92fb8254 ... RESULT OK`. From `Sunturn.log` copy the line
`feel lab: 22 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)` and count the `slot emission:
bkd_serit_* slot 0 'emit_card'` lines (expect 18). A mismatch in a digest is a real fault: report the first bad mark.

## 4. Five stills against the composites (silent: the replays' own pictures at their marks)
The composites are `previews/feel_lab/strip_dressed_<x>_full.jpg` (x 35, 42, 54, 62, 70; drawn, not lit: the
strip's shapes are flat, the lane's tops shown with the response the engine gave their old tint in K2). Take the
stills the silent way (`pc_silent_path.md`, "stills along a play-through", as round L did):
| composite x | the mark nearest to it | record |
|---|---|---|
| 35 | `sec5_gap_fall` (x ~34.3, on the zone-1 step top 1.74) | A |
| 42 | `sec7_second_pass` (x ~42.4) | A |
| 54 | `sec14_buffer` (x ~54.4) | A |
| 62 | `g3_post3` (post 3, x ~60.6) | goal |
| 70 | `g4_post6` (post 6, x ~70.5) | goal |
Put each still beside its composite in one picture (`strip_S_<x>.jpg`, engine left). Per still, one line each:
(a) the seam where the kerb meets the lane's top and the houses' feet behind: one street, or a visible step/line?
(b) does every card meet its neighbour (no light or dark slit between steps, no card standing off its block)?
(c) is the wall darker than the house row above it, and quieter (nothing on it pulls the eye off her)?
(d) the lane's top: does it read as the kerb's stone from above, or still as a flat slab (give its RGB at three points)?
(e) the cut in the lane at x 51.4-52.4 (stills at 54): stone inside, darker; its side faces stay flat dark (known).

**Tune as data** (one start per value, the house row is the anchor and does not change): if the strip cards are
brighter or darker than the composite shows them against the houses, change the `nits` of every `bkd_serit_*` entry
in `probe_feel.json` (all together; start 1.1, try 0.9 or 1.3) and start again; if the tops are off, change the lane
top tint (`#49555F`, every 0.01 m tall cube just under a top) the same way. Report the values you settled on; the
director writes them back into `pipeline/backdrop/serit/lab_cards.json` / `feel_tool.cpp`.

## 5. The frame rate (needs the screen: only when `pc_silent_path.md` rule 2 is met)
F1's frame-rate line at x 35 and x 62 beside round K's numbers (22 cards now, all opaque). If the screen cannot be
used, write "not measured" and why.

## 6. The friends' zip, as round K section 5
Unchanged steps; `Gen/Backdrops` stays in (now 22 cards: expect about 22 meshes, 22 material instances, 25 textures).
Proof table as round K plus the row **`Gen/Backdrops/bkd_serit_` > 0** (report the count). Smoke test: the lab opens
in zone 2 at dusk, the lane's front is stone. Report the zip's path, size (expect a few MB more than round K's),
build id; rename older zips to `GONDERME_<old name>`.

## 7. The report
`docs/handoff/pc_runs/<date>/feel_lab_roundS/REPORT.md`: the three Turkish lines for the owner first (the zip with its
full path and size; whether the import and the replays were clean; what he should look at: the stone under her),
then the import lines, the replays, the five pairs with their answers (a)-(e), the nits and the tint you settled on,
the frame rate (or why not), the zip with the proof table, every deviation from this brief.
