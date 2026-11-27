# Brief: the KARALTI TEAM — the evening halves of people, designed, shaded, moved and voiced as one

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You lead a small strike
team (one lead plus, if run as a workflow, a motion artist and a sound designer) on GÜNDÖNDÜ · SUNTURN, an atmospheric
2.5D game for adults about time, loss and letting go. In the town of Saatli every person's morning soul and evening
soul have come apart; the evening halves — the **karaltılar** — walk the evening streets, and Lale lifts the night off
them with the right hour of light on her pole. They are **lifted, never struck**. Gap plan row Q06, rank 5; it absorbs
`karalti-lookdev`, `karalti-motion`, `karalti-voice` (concept), the karaltı rows of `evening-fx` and, in phase 3,
`karalti-engine`. Three phases; each ends in a gate. Say how big each step is before you start.

## Why
The karaltı is the hardest visual problem of the game and the whole evening half rests on it. It has no picture
anywhere, one line in `ACTION.md` §9.4, and no sound concept. A wrong look makes this a monster game — the opposite of
the premise. Five of six critics ranked it in their top ten, and the realist warned that splitting look, motion and
voice across four teams guarantees four mismatched halves. So one team owns it end to end.

## Read first
1. `docs/QUALITY_BAR.md` §3 CH-3, §4 M-8, §6 S-1, §7 FX-6, §0b (violence and horror grammar refused).
2. `docs/design/PREMISE_V3.md` (all; §5 is the karaltı); `docs/design/saatli/research_self-and-shadow.md` (rules 1–18 —
   binding prohibitions); `docs/design/ACTION.md` A11 (behaviour, timings: telegraph 0.35 s, lunge 2.6 m/s, unveil
   4.0 s, follow 1.6 m/s; A11.6 the lift; A11.8 the wrong hour; A11.12 banned words), §9.4.
3. `docs/quality/characters-creatures.md` §1.4 (B15–B20), packages P1 and P13, §4 refuse; `animation-acting.md` M23 and
   P8; `audio.md` A4, F7 and P10; `vfx-atmosphere.md` E3, E4 and FX7.
4. `docs/design/character/LALE.md` (she must never read as one), `previews/kf1/KF1_A.jpg` (the night they live in),
   `pipeline/character/` (boards), `pipeline/charmotion/` (posing and strips), `pipeline/_explore/tripo_test3/chr_neighbour`
   and the draft Lale rig (test persons), `docs/quality/JUDGE_KIT.md` (blind protocol and meters, if landed).
5. The Saatli design when it lands (`docs/design/saatli/` synthesis: households); entry A until then.

## Where you write (and nowhere else)
`docs/design/character/KARALTI.md` (+ `KARALTI_TR.md`, half a page for the owner), `pipeline/_explore/karalti/**`,
`previews/character/karalti/**`, `pipeline/audio/karalti/**` and `previews/audio/karalti/**` (sound sketches). Phase 3
(engine) only after the director signs phase 2, through its own PC-round brief `docs/handoff/briefs/karalti_pc_round.md`.

## Deliver
**Phase 1 — design and look (wave 1).**
1. *Built from the person*: the person's own mesh and skeleton posed by a **pull** — a held posture of what they
   suppress — and draped in the **night cloth**, a second skinned shell 3–6 cm outside the body, longer than the body
   (hem to the ground, hiding the feet), on spring chains. No new anatomy, no claws, no size change.
2. *Shading*: three candidate materials at 05:17 and 20:00 — matte velvet dark below the street's value, never pure
   black, never flat; the edge takes the hour-band colour only when a flame of that band is near; the hem frays into
   soft drifting fibres, never tendrils. No eyes, no mouth, no glow.
3. Two slice karaltılar (seamstress, clockmaker; or the first two households of the synthesis) in full: pull, cloth,
   material, the morning person beside each.
4. *Sound concept* (sketches only): built from its own person's day sounds displaced in time (the baker's karaltı
   carries the oven door at the wrong hour), breath without lungs, cloth without weight, audible ≥ 2 s before it is on
   screen; never a growl, scream, stinger or braam.

**Phase 2 — motion, the lift and the wrong hour (wave 2).** Root glides at ≈ 1.0 m/s with no bob; feet hidden; test the
idea "a body on a stopped clock" (pose updated in held steps, e.g. 6 per second, under a smoothly moving cloth) against
fully smooth motion in a blind strip test; the telegraph lean 0.35 s with the edge brightening; the 2.6 m/s lunge as a
reach, never a pounce; wrapped round its lamp; pressing at a pool's edge; **the lift**: the cloth drawn upward off the
head like a birdcage cover, the person's face as a lit coloured plane for 0.6 s turned to its window, the night coming
off upward like dust (≤ 1.2 s) and catching the pole's band at its edges; **the wrong hour**: thin cold smoke round the
pole, the edge takes the band's colour — visibly *not* the lift; calmed stand; follow at 2 m, head turned to its window;
the reunion as stillness, never particles. No shadow from evening fire (QUALITY_BAR FX-6). Strips beside Lale's at the
game camera; sound sketches of the lift and the wrong hour synced to the strips.

**Phase 3 — the engine (wave 3).** The material contract (`lift` 0..1, `band_colour`, `edge_glow`, `hem_drift`) as core
outputs in the FrameView (patch request to the core lead), shell support behind `requires` checks, a PC round with
side-by-side previz vs engine frames at 20:00.

## Conditions
Python venv (bpy); renders `nice -n 10`, two threads, one at a time and only in a free render slot; look at every
picture and strip. Generator calls (if any) only through the PC helper, prompts with no names of the game, the owner
or the characters. Nothing of the engine vendor's content. No state-changing git; no names into outside services.
Refuse (characters §4, animation §4): a bestiary, templates or named types, boss forms, glowing eyes, ink, tar, goo,
particle dissolves into the sky, death or despawn animations, horror sound.

## Done means
- Phase 1: five fresh blind viewers (never told what a karaltı is) shown it at game size at night say a "person" word
  (*biri, insan, kadın, adam, gölge*) and never a "monster" word; ≥ 3/5 give a feeling of sadness, longing or unease, none
  disgust or comedy; shown one morning person's silhouette and four karaltılar they match ≥ 4/5; the body sits ≥ 0.04 L
  below its local background (judge kit `frame`); the director signs one of three materials and the pull method.
- Phase 2: the weight meter reads it as the opposite of Lale (no heel strike, no pelvis bob); the lift strip reads as
  "care" ≥ 4/5; lift vs wrong hour told apart ≥ 4/5; the owner, shown the lift strip with sound, describes what he
  saw without using a violence word (ACTION's phase-D gate question).
- Phase 3: previz vs engine within 0.05 L on the body and edge.

## Final answer (plain text, complete — it is saved as your report)
Per phase: what was made (paths), the blind answers verbatim in summary, the numbers, the decision asked of the
director, what still fails and the next change that would fix it.
