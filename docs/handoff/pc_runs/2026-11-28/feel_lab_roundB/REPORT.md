# Feel lab, round B (the strike and the plant): PC report, 2026-11-28

**Sahip için (Türkçe):**
1. `C:\Sunturn\Sunturn\Hisset.bat` dosyasına çift tıkla (kolu ÖNCE bağla). Tam ekran açılır. Bu bir hareket denemesidir, oyunun görüntüsü değildir.
2. Klavye: A / D koş, Shift yürü, Boşluk zıpla, **J** (ya da sol fare) vur, **K** (sağ fare ya da F) başlık, **S** aşağı (havada S + J: demire çakıp sıçra), E başa dön, Esc çıkış.
   Kol: sol çubuk koş, **A** zıpla, **X** vur, **LB** başlık, çubuk aşağı: aşağı, **B** başa dön.
3. 15 dakika kolla, sonra istersen 5 dakika klavyeyle kendi kendine oyna. Kimse bir şey anlatmasın. Sonra yardımcı sana altı kısa soru soracak.

Built commit: the merge `3c0b480`, which carries phase B and B.1 and the fix for B-023.

The owner is away ("sen devam et oyunu ben sonra denicem"), so this round ran everything unattended. Sections 5 to 7
(his play session, F5 trials, questions) are **waiting for the owner**. **No pad is connected** (checked again at the
end of the round: nothing but Windows' "XBOX Synthetic Gamepad Bus" driver).

## Summary (section 8's order)

1. **Build:** clean, **0 errors, 0 warnings**, 53 s, 15 compiles. No code change.
   - **Switches:** `st_strike.cpp.obj.rsp` contains no `/fp:` or `/arch:` itself. It includes
     `Sunturn.Shared.rsp`, which contains exactly **`/fp:precise`**. There is **no `/arch:` switch** (x64 default).
2. **Section 0 (round A run (b) again, the B-023 fix): RESULT OK.**
   - 17/17 marks, events 129/129, digest `e06ff4bfe487ebf8`.
   - **No `replay keys:` warning;** `replay keys: 17 frames waited` (one per mark, as expected).
   - Log: `roundA_b_keys_rerun_log.txt`.
3. **Run (a)** (phase B record): **RESULT OK.**
   - `replay marks: 19 OK, 0 MISMATCH; event mismatches: 0`.
   - `replay finished: 4784 updates, 19 marks, events 97/97 matched, digest cbc7a8223cfa5e66 expected cbc7a8223cfa5e66 RESULT OK`.
   - Exit 0, 101 s. That is B.1's digest, not the old `f686f6fec081f832`.
   - **Its full log was lost:** Windows file names ignore case, so my copy `B_a.log` was overwritten by the phase A
     run's `B_A.log`. The lines above are as the console printed them, and its pictures were kept.
4. **Run (b)** (keys): **RESULT OK.**
   - The same 19/19, 97/97, `cbc7a8223cfa5e66`.
   - **No `replay keys:` warning**; 19 frames waited.
   - Log: `B_b_keys_log.txt`, with every mark line and the measures.
5. **Phase A's record:** RESULT OK, 17/17, 129/129, `e06ff4bfe487ebf8` (`A_record_log.txt`).
6. **Garden keys regression:** RESULT OK, 10/10, 71/71, `a94078ac4b25c0dc` (`garden_keys_log.txt`).
7. **`Hisset.bat` (plain) opens phase B** in 19 s, full screen:
   - one J gave `lab 7.33s: contact port pole_takes_copy (post_1.port) hour 18:30 at x 54.00 y 1.74`;
   - then `lab feedback: pattern pole_takes_copy low 0.22 high 0.25`, the sub-bass cue and the 2-frame flash;
   - Esc quit.
   The module is built from the pulled sources, and no game or editor is running.

**Phase B measures** (run (b), identical record; from the log): played 39.87 s (4784 steps).
- First strike press 0.50 s; **first lamp struck 0.53 s**; **first bounce 2.35 s**.
- Strike presses 21, sweeps 14, whiffs 2, check-swings 2.
- Contacts: flame_gives 2, pole_takes_copy 1, from_younger 1, dry_tock 1, refused 1, iron 1, bell 2, sign 1.
- Plants: pressed 7, latched 6, bounces 6 (perfect 2); strike / plant confusions 0.
- Landings after a spring: light 2, ordinary 2; the light ones never at or over their spring's pulse.
- Hit-stops 16, frozen 94 steps, at most 16 in any 120.
- The motor peaks per pattern are in the log.
## 3. The two stills and my blind lines (written BEFORE reading sections 4 to 9)

`feel_b_start.jpg` (start_hour 10.5) and `feel_b_dusk.jpg` (19.5, working copy only, restored; git shows no change).
`-SunturnShotName` again did not rename the files (they came out as ScreenShot00345 / 00346).

**What I see, start (10.5):**
- A pale strip under a blue, cloudy sky; she stands centre-left, facing right, with the pole up over her shoulder.
- Left of her: two pale steps or blocks, and a dark vertical pit cut into the floor just behind her (lower left).
- Right of her, in a row:
  - a tall iron post close to her, with a **lit** lantern box at its top, a short arm ending in a brass knob, and a
    crossbar with a brass collar at about her shoulder height;
  - a short post with a brass cap on the ground;
  - a second tall post (lantern **unlit**, same arm and crossbar) standing against a large pale block;
  - a second brass-capped short post;
  - a third tall post (unlit) at the right edge;
  - a small dark lump on the ground at the far right edge.

**What I see, dusk (19.5):** the same, in deep blue. Only the first lantern burns: a warm pool on the floor around its
foot and on her. The other two lanterns are dark boxes; the brass caps and collars are hard to see.

**What I think she could strike, in the order I would strike them, and where:**
1. The first post's lantern box: right of her, high (the lit pane).
2. That post's crossbar or brass collar: right of her, mid height.
3. The first brass-capped short post: right, low (on the ground).
4. The second post's unlit lantern: right, high, against the block.
5. Its crossbar: right, mid.
6. The second short post's cap: right, low.
7. The third post's lantern, then its crossbar: far right, high and mid.
8. Maybe the brass knobs at the ends of the lantern arms: right, high.
9. Maybe the small dark thing at the far right edge: low. (A bird? A bell?)

Nothing left of her looks strikeable; the pit looks like something to avoid. At dusk I would find only the lit lantern
at once; I would have to look for the others.

**Compared afterwards with section 9:**
- I named post 1's lamp first, right of her and high: correct, it is what she strikes next.
- I also named bollard 1 (the brass cap on the floor), the lamps of posts 2 and 3, and their crossbars (the ladder
  bars), and I guessed the dark lump at the right edge was a bird (it is the pigeon).
- **Missed:** the brass crowns at the top of posts 1-4, which I took for decoration, and the posts' sign arms (my
  "brass knobs at the ends of the arms" may be them). The bells and the signs are not in these stills.
- At dusk only post 1's lamp reads at once.

## 4. Replay pictures (run (a); `b_18` from run (b)): is what section 9 names visible at 21 m?

| picture | named thing | visible? |
|---|---|---|
| `a_00_b0_start` | post 1's lamp, right of her, above her head | **yes**: the lit lantern is the brightest thing in the frame |
| `a_02_b2_bounce_give` | bollard 1's brass cap, then post 2's lamp | **yes**: the cap is small but distinct; post 2's lantern is lit |
| `a_05_b5_check_swing` | the pigeon on the floor right of her | **hard**: a small dark lump on the floor; readable only if you know it is there |
| `a_07_b7_bell` | the cold bell on its gallows ahead, high | **yes** as a dark hanging box on a gallows; **hard** to read as a *bell* |
| `a_09_b9_perfect_refused` | bollard 3, then post 5's lamp (with the small rose-gold sun) | bollard **yes**; the sun above post 5's lantern: **no**, not distinguishable at this size |
| `a_13_b13_high_bell` | the high bell far up ahead | **yes**: a dark box at the top of a tall gallows, top right; again **hard** to read as a bell |
| `a_14_b14_staircase` | bollard 4, then post 6's ladder bar (brass sleeve) | bollard **yes**; the sleeve **hard**: a small light glint on the bar |
| `a_15_b15_sign` | the first swinging sign ahead, high | **yes**: the double board on its T-shaped arm is clear |
| `b_18_b18_end` | nothing | the end of zone 2, as expected (from run (b), which matched) |

## 5-7. Waiting for the owner

His 15 minutes on the pad and 5 on the keyboard, any F5 trials and the six questions: **not done**. He is away and no
pad is connected. Owner records: none. My own idle sessions are in `records/unattended/`:
- `17.06.46`, the start still;
- `17.07.28`, the dusk still;
- `17.15.31`, the `Hisset.bat` check.

`feel.json` and `probe_feel.json` are unchanged. The dusk still's `start_hour` edit was put back; git shows no change.

## What I would change

- **The bells read as boxes, not bells**, at 21 m. A bell silhouette (a flared mouth) would help question 4.
- **Post 5's rose-gold sun is invisible at 21 m.** If it is meant to warn "morning only" before the strike, it needs
  more size or glow.
- **The pigeon is a dark lump**; a lighter breast or a moving head would make the check-swing's cause readable.
- `-SunturnShotName` still does not rename the feel lab's stills (as in round A).
