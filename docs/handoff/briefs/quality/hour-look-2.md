# Brief: HOUR-LOOK 2 — the pool as the flame's sun, motes as dust, day as shade (in the new look)

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior
look-development and lighting artist on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults. Gap plan row Q03,
rank 8 (impact 10). Run it after the flame book's lantern and candle exist (same render slot). Say how big each step is.

## Why
The mechanic is read through light: a kept flame brings back its hour in a pool. The old-look readability round
(`pipeline/_explore/hour_light/BLIND_ROUND1.md`) found that the cue reads at night but that **nobody could tell where
the light came from** (source 0–1 of 5), that white motes read as "fireflies" and pink ones as "magic", and that a kept
evening inside a day was invisible. KF1 in the new look shows the same pinpoints round the lantern (they read as fairy
lights). Without this package the game's main cue reads as decoration.

## Read first
1. `docs/QUALITY_BAR.md` §7 FX-4, FX-5 and §2 A-2 (the hour-light is the most saturated thing; only light has colour).
2. `docs/quality/vfx-atmosphere.md` §1.2 (H1–H6), audit rows V7–V12, packages FX5 and FX6, §4 refuse ("grading inside
   a circle", "glow as a fix").
3. `pipeline/_explore/hour_light/BLIND_ROUND1.md` (all of it) and `previews/_explore/hour_light/`.
4. `docs/design/MECHANIC.md` §1 (what carries an hour), §2, §4, R7 (seven bands, drift kinds), R12 (seams);
   `docs/design/PREMISE_V3.md` §2–§4 (four faces of the day, seams); `docs/ART_DIRECTION.md` §9.
5. `docs/design/FLAME_BOOK.md` and `previews/fx/flame/` (the flames you must use); `previews/kf1/KF1_A.jpg`;
   `pipeline/previz/kf1/` (read-only); `docs/quality/JUDGE_KIT.md` (use `judge.blind`, `fx`, `frame`).

## Where you write (and nowhere else)
`pipeline/_explore/hour_light_v2/**`, `previews/fx/hour/**`, `docs/design/HOUR_LOOK.md` (results and proposals;
Turkish summary first). Proposals to `MECHANIC.md` §4 go into HOUR_LOOK.md as a marked section for the director to
sign — never edit MECHANIC.md. Scratch `/tmp/sunturn-hourlook/`.

## Deliver
On KF1's street (your copy), composed to KF1's standard — no grey boxes:
1. **(a) A morning kept in the night**: Lokum's dawn under 05:17. **(b) A dusk kept in the day**: the lantern's 18:47
   at 11:00. **(c) The workshop's sunbeam** with ordinary neutral dust next to a kept pool (H6: dust is never mistaken
   for an hour).
2. **Motes redesigned** per H2: soft, out-of-round, size-varied (1.5–3 cm by night, 8–10 cm by day), forward-scattering
   (brighter between camera and flame), born at the flame, carried by the band's drift, thinning to nothing at the
   reach; no ring, no edge, no twinkle. Two or three candidates for the night palette.
3. **The pool's source**: brightest at the flame, shadows cast away from the flame point, the ground glow either
   dropped or tied to the flame (BLIND_ROUND1 §5).
4. **Day needs shade** (H4): a hidden soft shadow-caster high above the pool (a "cloud" blocking the sun inside the
   reach) with sky-only light below it, in which the flame, glass and windows glow — against two alternatives you
   propose. Write which engine flag the shadow-caster needs (to be verified by the PC helper; add the question to your
   report, not to the facts file).
5. **Band drift in greyscale** (H3): 2 s strips of the seven drifts with colour removed, for the cross-side pairs.
6. A blind round 2 through `judge.blind` on all of it (five fresh viewers, unprompted questions first: "what is
   different here, where does that light come from, what time is it there").
7. HOUR_LOOK.md: what won, the numbers, the proposals for MECHANIC §4, and one paragraph for the seam package (FX6)
   that starts from your result.

## Conditions
Python venv with bpy; CPU only, small sizes first; `nice -n 10`, two threads, one render at a time and only when the
machine has a free render slot; leave nothing running. Look at every picture. No colour grade masked to a circle, no
halo larger than 0.6 m, no sparkle (QUALITY_BAR §0b). No state-changing git; no names into outside services.

## Done means
H1 source named ≥ 4/5; H2 0/5 "sparkle / fireflies / magic / glitter / snow"; H4 ≥ 3/5 unprompted; H6 0/5 call the
workshop beam "another hour"; every frame passes the judge kit's `frame` exposure checks; the pictures are composed
(the director could show them to the owner).

## Final answer (plain text, complete — it is saved as your report)
The winning treatment in five lines; the blind numbers per statement with verbatim phrases; the proposals for
MECHANIC §4; the engine questions for the PC helper; what still fails and what would fix it.
