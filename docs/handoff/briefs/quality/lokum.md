# Brief: LOKUM — the tortoise and his lantern, to the same lengths as Lale

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior creature
designer and technical animator on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults. Lokum is a real tortoise
older than Lale's mother, her grandfather's since he was a boy, with a small brass candle lantern strapped to his shell
so he can be found in the garden after dark — the Tulip Era image of candles on tortoises. His attention is the hint
system; he is slow, stubborn, unsentimental, there. Gap plan row Q07, rank 13; it absorbs `lokum-extreme`,
`lokum-gait` and the Lokum half of `lokum-and-animals-acting`. Two phases. Say how big each step is.

## Why
The owner named him: *"Hair and such, the tortoise — they should move beautifully,"* and asked for "extreme lengths"
over the main character; Lokum is beside her in every scene and is the cover. Today he has no design document, no rig,
no gait, no clip. The generated model is the wrong species (spiky sulcata-like forelegs, glossy lumpy shell); the
lantern is new saturated gold with melted edges and no separate glass; in KF1 A he reads as a small glowing box. A
Turkish player who kept a tortoise notices a wrong animal at once.

## Read first
1. `docs/QUALITY_BAR.md` §3 CH-4, CH-7, §4 M-8, §0c (Lokum is slow and never carried).
2. `docs/quality/characters-creatures.md` §1.2 (B8–B12), audit rows A5–A10, packages P2 and P3, §4 refuse;
   `animation-acting.md` M22 and P10; `audio.md` F6 (his sound, for later).
3. `docs/design/DIRECTION_V2.md` §3 (Lokum), §4.6c; `docs/CHARACTERS.md` "Lokum"; `docs/ART_DIRECTION.md` §2.2, §8.4;
   `docs/design/MECHANIC.md` §5 (speed ≈ 0.6 m/s; attention as hints), §5.1; `docs/design/ACTION.md` §9.3
   (withdraw-and-peek); `docs/design/character/LALE.md` §3.3 (the scarf moment) and the cover frame.
4. `pipeline/_explore/tripo_test3/cmn_tortoise/`, `cmn_lokum_lantern/`, `REPORT.md`; `docs/handoff/reports/tripo__evaluation.md`;
   `docs/handoff/briefs/lale_round1_pc.md` (how generation rounds are sent to the PC helper); `pipeline/character/`
   (boards: `--height 0.17 --length 0.38`), `pipeline/charmotion/` (rigs, poses, springs, strips), the core's
   `st_rig` / `st_anim` data formats (`docs/DATA_FORMATS.md` §4); `previews/kf1/KF1_A.jpg`.

## Where you write (and nowhere else)
`docs/design/character/LOKUM.md` (+ `LOKUM_TR.md`, half a page), `pipeline/_explore/lokum/**`,
`previews/character/lokum/**`, `docs/handoff/briefs/lokum_pc_round.md` (generation round), and in phase 2
`Sunturn/Content/Sunturn/Data/rigs/lokum.json` and `Content/Sunturn/Data/clips/lokum_*` (new files only), a Lokum
rig script as a new file in `pipeline/charmotion/` (`lokum_rig.py`). Do not edit other charmotion modules; copy.

## Deliver
**Phase 1 — design and model (wave 1).**
1. A reference sheet from public natural-history descriptions (no copied photos): *Testudo graeca* carapace (high dome
   ≈ 45 % of length), single undivided supracaudal, large flat overlapping scales on the forelimbs, thigh spurs, blunt
   horny beak, the eye; how a seventy-year-old animal wears (smoothed scutes, faded growth rings, no pyramiding).
2. LOKUM.md: a scale drawing (0.38 m), the healed chipped left-rear marginal, the lantern (tarnished brass with a bright
   ring where hands lift it, one newer pane, panes as a separate glass material, wax on the felt only), the bell, felt
   pads, the harness buckled under the bridge so the shell can still roll; his morning / evening / cold states; what he
   never does (perform, be dressed, be cute).
3. Generator prompts for three variants (HD; "smooth flat overlapping scales on the forelegs", "low matte sheen";
   negative: spikes, sulcata, leopard pattern, glossy) and the lantern kept only if re-graded — sent as a PC-round brief
   file; then choose by the B8 checklist; lantern glass, wax drips and harness by code.
4. A board: turnaround, head close-up, legs close-up, the lantern detail, at game size by day and by night beside Lale.

**Phase 2 — rig, true gait and behaviour (wave 2).**
5. A custom quadruped rig (not the biped auto-rig): shell root, 4 legs × 3 joints + foot, neck ×3, head, a retract
   channel (neck and limbs pull in), tail stub, lantern chain ×2 and bell — names and springs in the core's format.
6. The gait as data: diagonal-couplet walk, duty factor ≥ 0.75, plastron clear, shell roll ±3–5° with slight pitch on
   the weight shift, head forward and level with a slow swing, feet planted on uneven cobbles. **The speed question**:
   strips at 0.3, 0.45 and 0.6 m/s with honest strides; write which reads as "an unhurried plod" and hand the choice to
   the design lead (lower speed, an authored longer stride accepted as stylisation, or Lale waiting) — never a scurry.
7. Clips: sleep, wake, walk, turn, look, crane (the hint), settle with the flame standing up a moment later, rise, hint
   plod, eat, pull in with hiss, withdraw-and-peek, shove through a gap, ride in the basket, bask; a procedural
   attention layer (head and neck look-at at tortoise speed; the extended neck as the hint); the lantern and bell on
   chains answering the gait.

## Conditions
Generation only through the PC helper and only under the owner's credit approval recorded in HANDOFF §2d, prompts with
no names. Renders `nice -n 10`, two threads, one at a time, in a free slot. Look at every picture and strip. No
engine-vendor content, no store-bought animation. No state-changing git; no names into outside services.

## Done means
- Phase 1: the B8 checklist passes on the board; at game size ≥ 4/5 blind viewers say "tortoise" unprompted by day and
  by night and name the lantern; a lit box is a fail; the lantern's static parts pass B11 (tarnish, separate glass).
- Phase 2: foot slide ≤ 5 mm per planted frame and ≤ 3 mm target on the judge kit's motion meters; lantern and bell
  settle ≤ 1.5 swings, no pop; a blind strip description "a tortoise walking slowly" ≥ 4/5; a 30 s behaviour strip
  draws "tortoise / old / slow" and never "cute / pet trick".

## Final answer (plain text, complete — it is saved as your report)
What was made (paths); the checklist line by line; the blind answers; the speed memo's recommendation; what the PC
round produced and cost in credits; what still fails and the next change.
