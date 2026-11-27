# Brief: LALE'S BODY — springs worth watching, one clip list, and all of her evening motion

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior character
animator and technical animator on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults. Lale is a night nurse of
thirty-one who came home the night after her grandfather's funeral; in the evenings she runs, jumps, vaults off lamp
posts and strikes lamps and iron with his lamplighter's pole. Gap plan row Q08, rank 6; it absorbs
`springs-beautiful`, `anim-bible` and `lale-locomotion`, and AD-45's eye-contact rule. Three parts; A and B start in
wave 1, C in wave 2. Say how big each step is.

## Why
The owner: *"Hair and such — they should move beautifully,"* and *"jumping, bouncing, hitting… focus on it being fun."*
The method is right (key poses as data, sampled by the core; hair, coat and bag on the core's spring chains) and the
toolchain is real (`pipeline/charmotion/`). But the first measurements fail: the braid swings at 0.49 Hz against a
designed 0.9 Hz and hangs 33° back while she walks (a limit-clamp bug fixed only in the prototype); strands need six
half-swings to settle; the watch aliases at 21.6 Hz; front coat panels sit inside the thighs; walk-start foot slide
279 mm; clip changes pop up to 432 mm. Three clip lists contradict each other and the core's list still holds the
rejected children's clips (`hop`, `cheer`, `wave`, `paint`). The run carries the pole like a lance.

## Read first
1. `docs/QUALITY_BAR.md` §4 (M-1…M-12), §1 G-1, §0b.
2. `docs/quality/animation-acting.md` all of §1, audit rows D3–D18 and D30–D31, packages P1, P4, P5, §4 refuse.
3. `docs/design/character/LALE.md` §3–§9, §11 (motion, springs §5 with frequencies, facing §5.8, the pole §7, the ten
   poses §9); `docs/design/DIRECTOR_NOTES.md` §8–§10; `docs/design/ACTION.md` §2.3, §9.1–9.4 (Tier-1 clips, the pole's
   slide), A1, A8.
4. `pipeline/charmotion/README.md`, `specs/lale_draft.json`, `specs/lale_draft_clips.json`, `measure.py`, `proto.py`
   (the spring fixes), `previews/character/motion/` (look at the strips and `lale_motion_measurements.json`);
   `docs/handoff/briefs/lale_motion_rnd.md` and its report when it lands (running tonight: do not redo it, build on it);
   `Core/st_player.h` (the old clip names), `Core/st_body.h` (body states), `Core/st_anim.h`.
5. `docs/quality/JUDGE_KIT.md` (motion plug-in and blind protocol) if landed.

## Where you write (and nowhere else)
`docs/design/ANIMATION_BIBLE.md` and `docs/design/ANIMASYON_TR.md` (one page), `docs/design/anim/clip_list.json`
(+ a validator script `pipeline/charmotion/clip_list_check.py`, new file), new pose and spec files under
`pipeline/charmotion/poses/` and `pipeline/charmotion/specs/` (do not overwrite `lale_draft*.json` while the motion
R&D agent runs; work on `lale_v2*.json` copies and merge when it has reported), `previews/character/motion/springs/**`,
`previews/character/motion/locomotion/**`. Core changes are **requests** to the core lead (they become the
`core-motion-runtime` package): write them in `docs/design/anim/core_requests.md`.

## Deliver
**A — the one clip list and the bible (wave 1, desk).** The motion principles in the game's own words (weight without
cartoon — the coat is the squash and stretch; few poses, exact timing; input beats animation; posture is emotion;
stillness is a rule); **the master clip list** merging ACTION §9.1–9.4, LALE.md §9 and §11, the puzzle verbs and the story
beats — per clip: id, owner (keyed / procedural / blend), tier, layer, loop, root speed, named key poses, frame counts at
60 Hz, events with frames, keyed chains, props, the gate it needs; the retired list with reasons (`hop`, `cheer`, `wave`,
`paint`, `stairs_*`, `ladder`, `pack_ride`, `flame_sneeze`, `trot`) and the replacement contract for `st_player.h` as a
patch proposal; the body-state → clip contract with `st_body` so the feel lab's mannequin and her clips speak one
language; the eye-contact rule (nothing looks into the lens, one authored exception); proposed wording to fix
ART_DIRECTION §8.3's stale speeds and "fidget loops".

**B — springs worth watching (wave 1, on the draft).** Tune to the design: braid a 0.9 Hz pendulum, never a whip; back
tails 1.4 Hz; fronts 1.2 Hz; coin hem heavier and late; strands settle in ≤ 3 half-swings; the watch rigid at game
distance or sub-stepped (no aliasing); author the hem's 2–4-frame lag on landing and its bell on take-off as keyed cloth;
one wind field. Slow-motion strips of the eight moments of LALE.md §5.1/5.3 (run, jump, landing, turn, strike, stop,
kneel, wind), "springs only" vs "keyed + springs" side by side. Same input at 30/60/144 fps within 1°.

**C — the evening body (wave 2, after the core runtime's blends and the round-2 finalist; bake-time IK until then).**
Idle (evening), walk, run with the trail carry (pole 5–10° down behind, flame low behind, never a lance; more forward
lean at 3.6 m/s; left arm pumping low), start, stop with the 0.10 m skid, turn skid (head leads), air set by vertical
velocity (rise / apex / fall), light and hard landing (pelvis drop by fall speed), roll (Tier 2), one-hand mantle with
the pole swung clear, sweep (a carpet-beater's arc, never a spin) + aim additive, plant extend, spring off iron, vault
(a push-over, never a pogo), socket plant-in and hold, check-swing gather, stop-and-look at people; the contact pose held
through hit-stop. A 60 s "breath" sequence played by the core (run, jump, plant, bounce ×3, vault, sweep, land, stop).

## Conditions
Python venv (bpy); renders and strips `nice -n 10`, two threads, one at a time, in a free render slot. Look at every
strip. No motion capture, no engine sample clips or retargets, no Animation Blueprint, no cloth simulation (DIRECTOR_NOTES
§8). No state-changing git; no names into outside services.

## Done means
- A: every clip named in any binding document appears once in `clip_list.json` or in its retired list with a reason;
  the check script reports zero orphans; the director signs.
- B: M-5 passes on the judge kit's motion meters (braid within ±15 % of 0.9 Hz, settle ≤ 1.5 swings, residual < 2° after
  1 s, walking lean < 5°, frame-rate difference ≤ 1°, front panels ≤ 2 % of frames and never visible at the game
  camera); blind viewers of the landing and turn strips use "heavy", "wool" or "swings", none "rubber", "stiff", "floaty".
- C: every clip passes M-1…M-4 and M-12; the 60 s sequence passes end to end; blind viewers describe "a woman running and
  vaulting with a long pole", not fighting, and "heavy / grown / tired" before "light / bouncy".

## Final answer (plain text, complete — it is saved as your report)
Per part: what was made (paths), the meter numbers before and after, the blind answers, the core requests written, what
still fails and the next change.
