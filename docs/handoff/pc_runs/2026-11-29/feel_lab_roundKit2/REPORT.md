# Feel lab round Kit2 (the kit's ground repaired): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. **Zip:** bu dosyanın bir sonraki güncellemesinde (önce bu rapor gönderiliyor). Yalnızca senin bakman için.
2. İçeri alma (ekransız), derleme ve dört kayıt temiz.
3. Yolun altındaki duvar artık lambaların ışığında bütün bir moloz taş duvar; kara zemin yok. Ayakları taş plakaların üstünde; soluk kareler gitti, vuruş yerlerinde direğin kendisinde küçük pirinç parıltıları var.

**Changed in this round:** nothing committed except this report and its stills. No configuration, facts, data or code
file. HEAD is `3eaaf72`. Every start used the silent path (hidden, off-screen, `-nosound`); the watchdog never fired.
Before each GPU start I checked that no Python or Blender render of the other helper was running.

## Import, orphan, build

- **The headless import** (`run_blocking()`, hidden, under the watchdog, which stayed clean): exit 0, **45 s**.
  - `found 158 meshes and 239 sounds in ...; 23 to import`.
  - 23 `kit piece` lines and 23 `imported as /Game/Sunturn/Gen/Kit/...` lines.
  - Then `Sunturn setup finished: 158 meshes, 239 sounds, 0 errors (32 s)`.
  - **Last line: `SunturnSetup: blocking run done, 23 imported, 0 failed`.**
- **The orphan:** I deleted `Sunturn/Content/Sunturn/Gen/Kit/pk_wall_garden_mx_en301/` (4.3 MB on disk) with the
  editor closed. `Gen/Kit` now holds 51 folders.
- **Build:** **Succeeded, 0 errors, 0 warnings**, 26 s.

## Three starts

- **The `feel lab:` lines:**
  - `kit: 134 of 134 pieces drawn as meshes; the ground complete (its cards and blocks hidden, its bed drawn)`;
  - `kit: 25 moving pieces drawn as meshes by the lab`;
  - `42 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)`.
  - No warning.
- **Frame rate:** **101.0, 109.1, 104.7; median 104.7**. Round Kit's median was 101.5 and round O's 118.1.

## Four replays (silent)

A 137/137 `687493cdf1204f21`, B 95/95 `e8476e68a6db4556`, goal 50/50 `34c1bfed92fb8254`, showpiece 128/128
`8425b391d40eb753`. **All RESULT OK.**

## The stills

`kit2_<x>.jpg`: engine left, then the draft (for x 60 also round Kit's before; for x 93 both `frame_93` and
`frame_95.3`). The full engine stills are `kit2_engine_<mark>.jpg`. The feet and strike-mark crops are
`kit2_feet_and_marks.jpg`. The dark stretch is in `kit2_b3_take_younger.jpg` and `kit2_b4_iron.jpg`.

1. **The wall: fixed.**
   - **What shows:** at every x from 52 to 79, the wall under the lane is **one continuous rubble wall** from the
     slabs down to the frame's bottom: stone beside stone, with its joints. There is no dark field between the
     stones. The draft agrees.
   - **Colour:** the engine's stone is **greener and greyer** than the drafts' warm brown.
   - **Brightness, in the patch the brief names** (columns 700-1000, rows 800-920 of `g4_post6`):

     | patch | now | round Kit (its still, scaled back) |
     |---|---|---|
     | wall | **45.2** | 41.1 (round Kit reported 30.3 for its own wall patch) |
     | the slab tops just above (columns 700-900, rows 745-765) | **67.6** | 75.5 |

     So the wall sits at about two thirds of the slabs. It reads as lit stone, not black, with no fill light.
   - **The tile joints** at x 61.7, 71.0, 80.3 and 89.6: I see **no line or gap** at the game's size.
2. **Her feet** (`sec14_buffer`, `g4_post6`): **her soles stand on the slabs' top**, neither sunk nor floating.
3. **The strike marks:**
   - **The pale 12 cm squares are gone.**
   - **The small warm glints** read as **metal worn bright on the piece itself**: the cross-bar's ends, the bracket
     arm's tip, the lantern's frame. None floats beside its piece.
   - **In the dark stretch** (`b3_take_younger`, `b4_iron`) the posts' bars and crowns can still be found by eye,
     but they are harder to pick out against the dark stair than round O's pale shapes were.
4. **The joins:**
   - **x 52.4** (`sec13_coyote`): a hard change, from the old card's dark coursed stone on the west of the void to the
     kit's lighter rubble wall on the east. It reads as two walls meeting across the void (a wall's end), not as a
     slot. There is no pale line.
   - **x 93** (`s4_perfect_plant`): the kit's rubble ends and the card `bkd_serit_17`'s darker coursed stone begins.
     It is a visible change of stone, but there is **no dark slot, hollow or pale line**.
5. **Worse than round O's zip?**
   - **Nothing is broken.** The wall is now stone where round O had cards, the lane is slabs, and the iron is real.
   - **Two things are weaker than round O:**
     - **the frame rate** (104.7 against 118.1);
     - **the strike points in the dark stretch,** which are less easy to find than round O's pale shapes.
   - Neither breaks the picture, so I am making the zip (next push).

## The zip and the screen items

- **The zip:** follows in the next push of this file.
- **The screen items:** not done yet, under their rules.
