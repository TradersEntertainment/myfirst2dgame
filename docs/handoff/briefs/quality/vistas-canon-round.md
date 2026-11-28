# Brief: THE VISTAS, ROUND 3 — on the signed calendar, with the mountain in its place, and mornings that are not evenings

From the creative director, 2026-11-28. You are the art director of environments and matte artist of GÜNDÖNDÜ · SUNTURN,
an atmospheric 2.5D side-on game for adults set in one Aegean hill town, Saatli, in the autumn of 2004. You continue the
vista round (workflow `sunturn-vistas`): its research, its true-sky tool (`pipeline/sky/`), its vista builder
(`pipeline/vista/`), its bible (`docs/design/VISTAS.md`) and its three studies (`previews/vistas/`, sheet
`previews/vistas/manzaralar.jpg`, the owner's page `docs/design/vistas/OZET_MANZARA_TR.md`). The owner had said:
*"Pay attention to the background landscapes — and make them artistic."* Round 2 got three pictures the director could
show him. This round makes the book TRUE to what was signed after it started, and closes the gates it never ran.
Say how big each step is before you start it.

## Why (four things changed under the round)
1. **The calendar is signed and it is not yours.** `docs/design/CANON.md` and `canon.json` (checker
   `pipeline/story/canon_check.py`): death Tue 5 Oct 2004 at 18:47 (that day's seen sunset); burial 6 Oct = day 1;
   **arrival Thu 7 Oct, 05:17 = day 2**; yedisi 12 Oct; Ramazan from Fri 15 Oct; clocks back in the night of 30/31 Oct
   (02:00 → 01:00); arife Sat 13 Nov = day 39; **kırkı Sun 14 Nov = day 40 = the first morning of the feast; the game
   ends that morning** (its first sunrise is its last morning: `docs/design/saatli/FINALE.md`). Your book and captions
   say 29 Oct for the 05:17 picture, 5 Dec for the fortieth day, 27 Oct for the death: all of that goes. A sunset "on
   the fortieth day" may not exist in the game at all; read STORY_V3's epilogue before you keep one.
2. **The mountain moves** (`docs/design/DIRECTOR_NOTES.md` §17.4). The east is LOW (about 1°: the sun's rim clears it
   at 06:58 on 14 Nov and the tower strikes seven) and the west is the SEA (the death minute is that day's seen
   sunset). Your high ridge stands to the NORTH, behind the town, in the backdrop of the north-facing play frame, where
   it hides no sunrise and no sunset of this autumn. "The land is the largest clock" becomes the mountain's own
   relief: spurs and ravines that turn their shadows through the day; its summit takes the first light and keeps the
   last. Rewrite the terrain model and every sentence that used the old shadow-withdrawing-across-the-plain clock.
3. **Morning and evening are never mirror images** (§18, binding; it came from strangers who read every dawn frame
   of the colour script as its dusk mirror, 0 of 5). The sun has a side (camera north: morning sun on the RIGHT, shadows
   to the left; evening sun on the LEFT over the sea, shadows to the right); the sea is the evening's and the land the
   morning's; two airs (washed, cool-shadowed, hard-edged, misted mornings; used, amber-and-violet, dusty, soft-edged
   evenings); two towns (things only a morning has, things only an evening has); early night against the small hours.
   These become rules of the bible with numbers, and a gate (below).
4. **The night is silver, not bluer**; the last sunrise is the only sky that looks into the sun and the only
   full-chroma sky of the game; an Aegean October noon is pale and hazed (§17.1, §17.3).
Also from this morning: the judge kit exists (`pipeline/judge`: run `frame` on every final and quote it); the first
frame's blind round (`previews/judge/blind_kf1/`): nobody read 05:17 as before dawn ("just after sunset"), the lower
third is dead ground, the left window is blown out. And a rule of respect you already found yourselves: no accidental
cross, star or crescent shapes on roofs, poles or graves; the only church-like building that may exist is a roofless
ruin of the town's Rum past.

## Read first
`docs/design/DIRECTOR_NOTES.md` §14.3, §16, §17, §18; `docs/design/CANON.md`; your own `VISTAS.md`, PASSES.md and the
round-2 report inside `docs/handoff/reports/` if it was written (else the sheet and the owner's page);
`docs/design/COLOUR_SCRIPT.md` (the sixteen beats, their true suns; its blind result §5); `docs/design/saatli/FINALE.md`
and STORY_V3 (which skies the story really has); `docs/handoff/briefs/kf1_round2.md`, `vista_kf1_integration.md`,
`vista_pc_round.md`; `docs/quality/JUDGE_KIT.md`.

## Where you write (and nowhere else)
`docs/design/VISTAS.md`, `docs/design/vistas/**`, `pipeline/vista/**`, `pipeline/sky/**` (additive; keep its tests
green), `pipeline/tests/test_vista*.py`, `previews/vistas/**`, `docs/handoff/briefs/vista_kf1_integration.md`,
`docs/handoff/briefs/vista_pc_round.md`, and your report. The section of ART_DIRECTION you drafted stays a draft file in
`docs/design/vistas/`; the director pastes it.

## Deliver (desk work first; the machine is shared: renders one at a time, small while developing)
1. **The book on the canon.** Every date, hour, moon, planet and event in VISTAS.md, MOMENTS, the hour script, the
   captions and the code's study files re-derived from `pipeline/sky` on canon dates; `canon_check.py` reports ZERO
   findings in your files. A table "the skies the story really has": for each beat of the colour script and each
   story day that shows sky, the true sun, moon (phase, altitude, azimuth), planets, twilight, and what is in or out
   of a north frame. Gifts of the real calendar to use as far secrets, each checked with the tool: the first crescent
   of Ramazan in the dusk of mid-October; the total lunar eclipse before dawn on 28 Oct (a copper moon low over the
   sea, at sahur); Venus and Jupiter before dawn in early November; the arife's and the feast's skies.
2. **The land re-seated**: the terrain model with the mountain north, the low east, the sea west; the play street's
   place on it; where each "open" frame looks (which named frames may turn west to the sea or east to the last
   sunrise: say them, there must be few); the mountain's relief as a sundial with a drawing of its shadows at five
   hours.
3. **The morning and evening rules as numbers** in the bible (side of light, shadow hue and edge hardness, haze
   colour and visibility, mist, the sea's value against the sky, what the town shows), and the same pair for early
   night against the small hours and against the hour before dawn (where is the first paleness).
4. **Three pictures re-made, one new** (finals at 1920 wide here; write the PC brief for 3840 finals on the GPU):
   - **A, THE ARRIVAL, Thu 7 Oct 2004, 05:17** (this is KF1's backdrop and the game's first image): a town ASLEEP,
     before Ramazan: no sahur windows, no flags; the bakery's one lit pane and his lantern; the stopped dial reading
     5:17; the true sky of that minute (the waning moon is high in the east and out of a north frame; what IS in
     frame; where the first paleness will come); it must read as "before dawn", not "after sunset" (the first
     frame's strangers failed this). Keep the 29 October night as its own frame only if the story has it.
   - **B, a gurup the story really has** (choose with the canon: the death's own hour seen again on a later evening
     is one candidate), with the evening's signatures of §18.
   - **C, a morning that cannot be an evening**, same place as B or as A so that the pair can be tested.
   - **D, the last sunrise, Sun 14 Nov 2004, 06:58, from the belfry looking east**: the only sky that looks into the
     sun. A first study.
   Each with its notan first, its judge-kit report, its layers sheet, and what you changed after looking.
5. **Blind rounds** (the workflow runs them; prepare the neutral folders and exact prompts): (i) the pair gate: the
   same place by morning and by evening, unlabelled: "which is the morning, and what tells you?" (pass 4 of 5);
   (ii) A alone: "what time of day is this, and how do you know?" (pass: before dawn or very early morning, 4 of 5);
   (iii) each backdrop alone: "what is this picture from?" (pass: called a picture or a painting, not a 3D model or a
   test scene, 4 of 5; and never "low-poly").
6. **The two briefs updated**: `vista_kf1_integration.md` (the arrival backdrop for KF1 round 2, with the judge
   kit's numbers the frame must reach and the blind gates) and `vista_pc_round.md` (the first engine test of one
   relightable layer; finals on the GPU).
7. `OZET_MANZARA_TR.md` rewritten for the owner on the true dates, with what changed and why, and at most two
   yes/no questions that are truly his (taste); the three questions of round 2 are answered by the director: open
   vistas at f/2.8, yes; the standing eye at the gurup terrace, yes; no sunset on the fortieth day.

## Done means
`canon_check.py`: 0 findings in the vista files. The four pictures exist, each opened and judged, each with a
judge-kit `frame` report quoted. The pair gate and the arrival's hour gate pass with strangers, or the report says
plainly what they said and what you would change next. The two briefs are current. Nothing in the book contradicts
DIRECTOR_NOTES §17 and §18.

## Final answer (plain text, complete — it is saved as your report)
The skies table in ten lines; the land in five; the morning and evening numbers; per picture what you see, the judge's
numbers, what strangers said; what is still below "a picture someone stops for" and the next change that would raise
it most; the PC brief files to send; the two questions for the owner, if any.
