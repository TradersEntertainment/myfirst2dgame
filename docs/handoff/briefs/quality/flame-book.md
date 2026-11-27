# Brief: the FLAME BOOK — the flame bible and the look-dev of every flame in the game

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior effects
artist and look-development lead on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults whose one rule is
*"Ateş, yakıldığı saati unutmaz"* — fire does not forget the hour it was lit. Gap plan row Q02, rank 2. Every critic
put it in their top three. A real, multi-hour job; say how big each step is before you start.

## Why
Fire is the star of the game and it has no face. Every picture so far shows a flame as a blown-out blob (KF1, the
lantern behind its glass), a white sphere (Lokum's candle in the real engine reads as a bulb), or nothing (the pole in
Lale's strike strip carries no flame). Electric street lamps stay in Saatli, so telling a flame from a bulb at a
glance is part of the rule. Every verb of the game is a change of a flame's state. This book makes every flame of the
game look like fire and carry its hour, at 6 px and up close.

## Read first
1. `docs/QUALITY_BAR.md` §7 (FX-1…FX-3, FX-8) and §0; the flame statements are your "done".
2. `docs/quality/vfx-atmosphere.md` §1.1, the audit rows V1–V6, V32–V34, package FX2, §4 refuse.
3. `docs/design/MECHANIC.md` §2.2 (kindle bloom, meeting, timings), R1.4–R1.5, R7.1–R7.2 (bands; the glass takes the
   band, the fire is fire); `docs/design/ACTION.md` A6, A8.2 (the flame never freezes in hit-stop), §9.2 (the pole);
   `docs/design/character/LALE.md` §5.7 and §7 (the pole's hook, lidded wick cup, hood); `docs/ART_DIRECTION.md` §5–§6
   and §9 (nits table, "a bulb hums, a flame flickers").
4. `previews/kf1/KF1_A.jpg`, `pass_10_A.jpg`, `detail_lantern_clock_window.jpg`; `previews/demo1/unreal_gecenin_icinde_ogle.jpg`;
   `previews/character/motion/` (the pole without fire); `pipeline/previz/kf1/` (the scene you build on).
5. `docs/quality/JUDGE_KIT.md` if the judge kit has landed (use its `strip` and `fx` plug-ins); if not, write your own
   minimal strip and six-pixel sheet inside your folder and say so.

## Where you write (and nowhere else)
`docs/design/FLAME_BOOK.md` (Turkish summary first), `pipeline/previz/flame/**`, `previews/fx/flame/**`. Read-only:
`pipeline/previz/kf1/` (copy the scene, do not edit it — the KF1 artist is working in it tonight). Scratch
`/tmp/sunturn-flame/`.

## Deliver
1. **FLAME_BOOK.md**: per flame type — Lokum's candle, the taper, the pole's wick under its hood, grandfather's
   lantern (18:47), the six oil lamps of the tower lane, the bakery oven seen through its door, a match, the failing
   plastic lighter, and the electric lamp as the counter-example — its size, colour zones (dark zone round a black
   wick, small blue base, luminous body `#FFE2B0` → `#FFB46B`, soft tip), idle flicker (0.5–3 Hz, ≤ 8 %), lean response
   (trails motion within 0.1 s, one overshoot, settles 0.4–0.8 s), gutter (≥ 60 %, 10 Hz flutter decaying ≤ 0.8 s,
   always recovers), every state change of FX-3 with frame timings (kindle, the giver's bloom 1 → 0.3 → 1.25 → 1,
   refused catch, cap, snuff, blow-out, pinch with its smoke thread), its glass and how the glass takes the band, its
   halo (≤ 0.6 m, never a sphere), its smoke, and its sound hook (one flicker signal shared with light and sound).
2. **A flame card rig in Blender** (`pipeline/previz/flame/`): 2–3 camera-facing cards with a procedural noise shader
   driven by `lean`, `height`, `intensity`, `state`, `state_t` — **the same parameter names the engine material and the
   core's future `FlameView` will use** (write them as a table in the book so the core and shell teams adopt them).
   The flame's light follows its lean (±2–3 cm) so shadows breathe.
3. **Pictures** in `previews/fx/flame/`: a close-up sheet (≥ 80 px flames) of every type and state; a game-camera sheet
   at 1080p from KF1's camera with each flame in place; 60-frame strips of kindle, meeting, cap, pinch, blow-out and
   gutter; a "flame or bulb, which band" six-pixel sheet for blind viewers (all seven bands, night and day).
4. A re-render of KF1 A's lantern and Lokum's candle with the new flames (your copy of the scene), side by side with
   pass 10.

## Conditions
- Python `/opt/sunturn/venv/bin/python` (bpy). CPU only: develop at small sizes and low samples; `nice -n 10`, two
  threads, **never two renders of yours at once**, and wait for a free render slot if two renders are already running
  on the machine (check with `ps`); leave nothing running.
- Look at every picture you make; never describe one you did not open. No placeholder in any sheet shown to the owner.
- No Niagara, no engine sample effect, no sparkle, no sword-trail look (QUALITY_BAR §0b). No state-changing git command;
  no project or owner names into any outside service.

## Done means
- FX-1 and FX-2 pass on the judge kit's (or your) meters: idle flicker in band; light/shape correlation ≥ 0.8 on a strip.
- FX-3: every state change exists as a strip and none is a cut.
- A blind round (five fresh viewers, no context): ≥ 4/5 say "flame" not "bulb" for each flame type at 6 px, and name the
  band from the glass for the cross-side pairs; 0/5 say "sparkle" or "magic".
- The director signs one picture per type (you deliver the contact sheet for it).

## Final answer (plain text, complete — it is saved as your report)
What each flame now is, in one line each; the meter numbers; the blind round verbatim summary; the parameter table for
the core and engine teams; before/after of the KF1 lantern in three lines; what is still short of the bar and the
next change that would raise it most.
