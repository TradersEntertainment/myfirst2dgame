# PC round brief, feel lab pass S stage 2a: the street's east end opens to the valley (round 2)

From the creative director, 2026-11-29. Read first: `docs/handoff/briefs/pc_silent_path.md` (binding: no key, no
window), `docs/handoff/briefs/feel_lab_pc_roundS.md` (the import of the strip's cards, the stills against the
composites, the nits as data, the zip: this round repeats it for the east end), `docs/handoff/reports/feel_lab__S2a_final.md`
(what changed). **New this round: cards that lie.** Some stone cards are now flat (the lane's tops) or side-on (the
flanks the camera sees). Nothing in the shell changed: a card is placed by its position and its GLB carries the quad
as it lies. Whether the import keeps them so is the first thing this round proves.

## 0. Sahip için (üç satır)
1. Sokağın doğu ucu ikinci kez elden geçti: yürünen yol artık taş (arnavut kaldırımı, bordür, terasta düz taşlar),
   evlerin dibindeki kara şerit kaldırımın taş yüzü, vadinin önünde ışık alan taş bir korkuluk; konakta ve son evde
   odalar yanıyor, son evin duvarında bir fener var. Vadide tarlalar, dağda kaya ve günün son pembe ışığı.
2. Yardımcı yeni kartları PC'de içeri alacak, oyunu sessizce açıp sırıkla atlamanın olduğu yerde fotoğraflar çekecek,
   bizim çizimlerimizle yan yana koyacak, yere yatan taş kartların doğru durduğunu ve parlaklığı ölçecek, zip'i yenileyecek.
3. Sizden istenen: yeni zip gelince boşluğun üstünden bir kez atlayın ve tek cümle yazın: "sokak burada bitiyor mu, açılıyor mu?"

## 1. What changed (all unverified in the engine)
| file | what |
|---|---|
| `bkd_gurup_front_2.glb` (changed) | the house row's tile x 69.75-92: **its pixels from x 79.2 on** are a new render (three lit rooms in the townhouse, a house on the upper terrace, the terrace wall's coping); west of 79.2 byte for byte the old picture |
| `bkd_gurup_front_3.glb` (changed) | the row's end x 92-112: two lit rooms and a wall lantern on the last house; the parapet is no longer in it |
| `bkd_gurup_far_1.glb` (changed) | the view (opaque, z 3.5): fields, groves, the range with its rose summit |
| `bkd_serit_16.glb` (changed) | the old stretch's long stone card: **only east of x 78.0** (the wall rendered again without the ashlar patch and the pier at 88.8); its west part byte for byte |
| `bkd_serit_17..25` (changed / new) | the east faces (17-20), the gate pier's cap slab and cap block (21, 22) and plinth (23), each 1 cm proud, the pier (24), the wall past the gate (25) |
| `bkd_serit_26..32` (new) **lying flat** | the lane's tops: x 78.7-93, 93-93.5, 97.5-100.5, the terrace, the step, the landing, past the gate; `"facing": "up"` in `probe_feel.json`; each 6 mm above its block's top |
| `bkd_serit_33..36` (new) **side-on** | the west flanks of the terrace (x 93.5), the step (100.5), the landing (101.1) and the gate pier (103.0, y 0.14-4.3); `"facing": "west"`; 1 cm west of the face |
| `bkd_serit_37` (new) | the lane's back at z 1.22, x 78.7-107.2: the raised pavement's kerb face, then the parapet; **cut-out** (MASK 0.5) like the house row |
| `Content/Sunturn/Data/assets.json`, `probe_feel.json` | `backdrop` now **44 cards** (6 street + 38 strip); 11 carry a `"facing"`; nits as before (street 1.1, stone 1.8) |
| `Shell/Demo/st_feel_lab.{h,cpp}`, `native/demo/feel_tool.cpp` | `LabCard.facing` read and written (data only; `PlaceFeelBackdrop` places as before). **Build needed.** |

## 2. Pull, import, build
1. Close the editor. Pull.
2. **The import**, as round S section 2 (rule 2 of the silent path decides whether the editor may open visibly). In
   `Saved/Logs/SunturnSetup.log` expect the changed and new cards to import: `bkd_gurup_front_2`, `bkd_gurup_front_3`,
   `bkd_gurup_far_1`, `bkd_serit_16` .. `bkd_serit_37` (one `backdrop card <id>: ...` line and one `imported as
   /Game/Sunturn/Gen/Backdrops/...` line each). Copy the lines for `bkd_serit_26` (a top), `bkd_serit_36` (the pier's
   flank) and `bkd_serit_37` (the back, cut-out: same texture count as a house-row tile) in full; count the rest.
3. **The lying cards' shape after import** (new; the editor's Python, read-only, rule 2 permitting; else from the
   import log's bounds if it prints them): for `bkd_serit_26` the static mesh's bounding box must be about 1430 x 202
   x 0 cm (flat: x by depth, no height); for `bkd_serit_36` about 0 x 202 x 416 cm (side-on: no width). If either came
   in standing upright like the others, stop and report: the import re-orients the quads and the round cannot go on.
4. The texture setting as round K 2.3 / round S, for the new textures too. **Mips:** report whether the backdrop
   textures have mipmaps. A top is seen at a grazing angle (2 m of depth in about 30 px): without mips it may shimmer
   when the camera moves; see 5.3.
5. `Sunturn\Derle.bat`: 0 errors, 0 warnings expected (st_feel_lab changed: the build is needed).

## 3. The replays (nothing of the game moved)
A `digest 687493cdf1204f21 ... RESULT OK`, B `events 95/95 matched, digest e8476e68a6db4556 ... RESULT OK`, goal
`events 50/50 matched, digest 34c1bfed92fb8254 ... RESULT OK`, breath `events 128/128 matched, digest 8425b391d40eb753
... RESULT OK`. From `Sunturn.log` copy the line `feel lab: 44 backdrop cards behind the strip, 0 skipped (goal end hour
20.60)`, count the `slot emission: bkd_* slot 0 'emit_card'` lines (expect 44) and copy any warning that names
`facing`. A digest mismatch is a real fault: report the first bad mark.

## 4. One silent start and the east end's stills against the composites
1. **The start** (`S2a_start.jpg`, `-SunturnShot=10 -SunturnShotName=S2a_start -SunturnShotQuit`): the lab opens at
   x ~54 as before. **The proof that the old stretch did not change:** beside round S2's
   `docs/handoff/pc_runs/2026-11-29/feel_lab_roundS/S2_start.jpg`, the same three points as round M (wall, house, lane
   top in the shade: 13.5 / 30.6 / 27.0); any difference beyond 0.5 is a fault to report.
2. **The east end, from the breath record** (silent, the replay's own pictures at its marks, as round M took them):
   `s3_exhale` (x ~82), `s4_vault_gap` (x ~86-88), `s4_ordinary_plant`, `s4_perfect_plant`, `s4_upper_landing`
   (camera at rest, x 97). The composites drawn from the lab's data are `previews/feel_lab/east/frame_<x>.jpg` for x
   82, 84, 86, 87, 88, 90, 92, 94, 97 (the lab's pale stand-in at the camera's x, no words). Put each still beside the
   composite nearest to its camera x (`east_S2a_<mark>.jpg`, engine left) and answer per still, one line each:
   (a) **the lane's tops:** stone (setts, the kerb's lit lip, the terrace's flags) or still a flat band? Any flicker
       of two surfaces fighting (the top card and the block's top skin under it)? Where the new paving starts
       (x 78.7, visible at the left of x 82-86 stills): is the step from the old flat top a hard edge?
   (b) **the lane's back:** under the houses' feet the pavement's kerb face; from x 95.4 the parapet with its lit
       coping. Do the posts (x 81.6, 89.6, standing behind it) stand on it, their feet hidden?
   (c) **the flanks:** the terrace's (from the stills at x < 93.5), the step's and landing's and the gate pier's (at
       x 97): stone, side-on, meeting their faces at the corner? Or missing, or upright, or seen from behind (dark)?
       **The pier's west face** (the director's pale face of round M): stone now?
   (d) the view and the row's end: the last house with its lit rooms and lantern, the seam at x 92 (none expected:
       one render), the seam at x 79.2 in the townhouse (old pixels west, new east: none expected); **anything bright
       behind where she flies** (x 96-102, y 0.5-4)? She must read as a dark figure at the plant and the landing.
   (e) the view card's west edge (x 94.5, z 3.5) stays hidden behind the last house, its chimney and the cypress.
3. **Brightness as data** (one start per value; the house row and the old stretch are the anchors):
   - the tops (`bkd_serit_26..32`) at the strip's 1.8: against the old lane's lit top skin left of x 78.7 in the x
     82-86 stills. If the tops read clearly darker or brighter than that skin, try 1.4 and 2.3 for them only;
   - the back card `bkd_serit_37` and the flanks `33..36` at 1.8: against the wall below them;
   - the re-rendered tiles take the house row's 1.1, the view 1.1 (as round 1).
   Report the values you settled on; the director writes them back.

## 5. Needs the screen (only when `pc_silent_path.md` rule 2 is met)
1. The approach from x 78 to 97 by hand: does the view slide like a painted layer (known); does the lane read as one
   stone surface where the old ends and the new starts.
2. The frame rate (F1) at x 97 beside round S's (44 cards now).
3. **Shimmer:** walk slowly over x 80-92 and watch the lane's top band: if it sparkles or crawls, say so; the fix is
   mips on the tops' textures (the director decides; report only).
If the screen cannot be used, write "not measured" and why.

## 6. The friends' zip, as round S section 6
Unchanged steps; `Gen/Backdrops` now 44 cards (about 44 meshes, 44 material instances, 44 textures). Proof table as
round S with `Gen/Backdrops/bkd_gurup_` and `Gen/Backdrops/bkd_serit_` counts. Smoke test: the lab opens at dusk, the
lane's front is stone. Report the zip's path, size, build id; rename older zips to `GONDERME_<old name>`.

## 7. The report
`docs/handoff/pc_runs/<date>/feel_lab_roundS2a/REPORT.md`: the three Turkish lines for the owner first (the zip with its
full path and size; whether the import, the lying cards and the replays were clean; what he should look at: the vault
over the gap at the street's end), then the import lines, the lying cards' bounds (2.3), mips (2.4), the replays, the
start against `S2_start.jpg`, the east pairs with their answers (a)-(e), the nits you settled on, the screen items (or
why not), the zip with the proof table, every deviation from this brief.
