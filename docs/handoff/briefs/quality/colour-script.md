# Brief: THE COLOUR SCRIPT OF SAATLI — a provisional strip of the whole story tonight, the full script when the town is signed

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior colour and
lighting artist on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults in which only light has colour. Gap plan row
Q14, rank 14 (impact 10; the cheapest impact-10 row). Phase 1 tonight (provisional, cost ≈ 3); phase 2 when `SAATLI.md`
lands (≈ 4 more). Say how big each step is.

## Why
The game has no colour script at all: `ART_DIRECTION.md` §4.3 is a palette table for the retired world journey. In one
town with four faces of the day and forty days, the same streets repeat, so the emotional colour arc must be designed or
every scene will be graded alone and the game will be one long blue night. The realist critic: a one-page provisional strip
of a few thumbnails is enough until the story is re-plotted; the full script comes after. The owner should be able to see
"how the feeling of the game changes from start to end" without asking.

## Read first
1. `docs/QUALITY_BAR.md` §2 A-1…A-4, §0b (no "colour returns to a grey world" as reward).
2. `docs/quality/art-environment.md` §1.1, audit rows A1–A2, A8–A9, package WP2, §4 refuse.
3. `docs/design/DIRECTION_V2.md` §2b, §4 (4.3 colour belongs to light; 4.6d the backdrop is a painting);
   `docs/design/PREMISE_V3.md` §2–§6 (the four faces of the day; seams; the ending); `docs/design/saatli/entry_A-dial.md` and
   `entry_D-forty-days.md`; `docs/design/saatli/research_the-real-town.md` §0 (the calendar); `docs/ART_DIRECTION.md` §4–§5, §9, §14.
4. `previews/kf1/KF1_A.jpg`, `KF1_B.jpg`, `PASSES.md` (the one finished-ish frame and its numbers); the vista round's
   `docs/design/vistas/VISTAS_DRAFT.md` and `pipeline/sky/` (true skies for any date and hour).
5. `docs/quality/JUDGE_KIT.md` (`frame` plug-in, strip checks) if landed; `docs/design/saatli/STORY_REVIEW.md` (the beat board)
   if the story-spine package has written it.

## Where you write (and nowhere else)
`docs/design/COLOUR_SCRIPT.md` (Turkish summary first), `pipeline/previz/colour_script/**`, `previews/colour_script/**`.
Read-only on `pipeline/previz/kf1/` (copy what you need). Scratch `/tmp/sunturn-colour/`.

## Deliver
**Phase 1 (tonight, provisional).** A beat list of 12–16 beats from PREMISE_V3, entry A/D and the calendar (arrival at 05:17;
the first dusk and the cover; a morning on the main street; noon; an evening iron run; midnight; the first seam; the clock
change night; Ramadan before sahur; a storm or the outage; the kırkı's Bayram morning; the putting-out; the first sunrise
she allows). One painted-in-code frame per beat at 480×270 (Blender, block-out geometry of KF1's street and simple masses
are fine — the point is light, value and hue, not detail; letterbox where the beat is a poster), the strip
`colour_script_strip_v0.jpg`, a value-only strip, and per beat: key, key colour, mean L target, dominant hue, the hour-band in
play, one line of feeling, and what the neighbours do (contrast logic). The arc in one paragraph: where the game is coldest,
where it first gets warm, where saturation peaks (the seams), and why the last sunrise is the only full-chroma sky the story
earns. Mark every frame "taslak renk şeridi" in a corner.

**Phase 2 (when SAATLI.md and the beat board land).** Re-cut to ≈ 30–40 beats, every scene document then names its beat id;
the frames at the same size; the strip and its checks; hand-over notes for the light-plots package.

## Conditions
Python venv (bpy); CPU only — 480×270 at low samples with the denoiser; `nice -n 10`, two threads, one render at a time and
only in a free render slot; leave nothing running. Look at every frame. No painterly filter, no LUT that colours the whole
frame in place of light. No state-changing git; no names into outside services.

## Done means
The judge kit's strip check (or your own measured equivalent) passes: no two adjacent beats share both key hue and mean
value; every night frame has ≥ 2 light hues each ≥ 1.5 % of the frame and no hue band > 85 %; a blind viewer names the four
faces of the day from the strip alone ≥ 4/5; the director signs phase 1 as the provisional reference.

## Final answer (plain text, complete — it is saved as your report)
The beat list with one line each; the arc paragraph; the checks' numbers; the blind answers; what phase 2 needs from the
Saatli synthesis; what you could not check.
