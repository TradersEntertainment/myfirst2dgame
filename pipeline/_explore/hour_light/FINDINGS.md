# Hour-light readability look-dev ("Saat Bahçesi" in Blender, the OLD storybook look) — findings

Saved by the director from the agent's final report (2026-11-27, night); the agent could not write this file
itself. The experiment answers "do the cues of a pool of another hour read to a stranger in a still picture",
not "is this the look" (the look was retired the same evening: `docs/design/DIRECTION_V2.md`).
Pictures: `previews/_explore/hour_light/` (`final_*.jpg`, `final_layer1_*.jpg`, `baseline_sheet.jpg`,
`final_sheet.jpg`, `explore/`). Blind set and key: `/tmp/sunturn-hourlight-blind/` (not in the repository;
the key is copied to `pipeline/_explore/hour_light/blind_round1_key.json`).

---

I built the Hour Garden, rendered the seven frames with the design's own cue values and with my recommended treatment, and prepared the blind set and key. Short answer: with the design's values as written, a stranger sees which cottage is different but not that it is at another time of day. With the recommended treatment the night pictures read at a glance; the day pictures probably read, but less surely.

**I could not write `pipeline/_explore/hour_light/FINDINGS.md`**: the harness blocks report `.md` files from sub-agents. Its full content is in section 9 below, ready to save. No git commands were run, and no Blender process is left running.

## 1. What I built (`pipeline/_explore/hour_light/`)
- **`hourgarden.py`** (no bpy): the CORE_DELTA §6.2 object table, `state_at(kind, hour)` for every track, the lamp and Lokum sources, the T5 occluder, the seven frames, and the resolver exactly as R2–R5 say. `python hourgarden.py` prints each object's local hour, its source and every near miss.
- **`build.py`** (style-B code, one Blender process):
- Three 4 m cottages at x 3, 9, 15.
- Every object of the place in all its states: lit/dark window, morning-glory window box open/shut, the two akşam sefası plants open/shut, the cat in four poses, frost crust, laundry line with sheets, stovepipe smoke.
- Bracket lamps, Lokum (settled and walking), Lale idle at x 6, the T5 low wall.
- An optional "woman at the window" (05:00–08:30).
- Noon (from style B) and a new 20:00 blue hour.
- The §6.2 camera: 20 m, centred on x 9, 2.6 m high, looking at 1.4 m, vertical FOV 24.7°.
- **`render.py`**: `--layers all|1|1,2,3,5,6`, cue values from `--cfg` or `--cfgfile`, and `--variants` to render many versions from one build. The extra look-dev switches (rim, mist, sky fill, figure, little-sun aim) live in the config.
- **`recommended.json`**: the recommended values. An empty config is the baseline.
- **`sheet.py`, `crop.py`, `blind.py`**: contact sheets, inspection crops, the blind set and key.

Light units: TECH_SPEC's noon 10 lux = style-B's 7 W/m². I measured Cycles directly, which gives 1 cd = 8.80 W of Blender point power and 1 nit = 0.7 emission strength.

## 2. Data problems the resolver found before any rendering
1. **Laundry on Lokum's edge.** The laundry anchor is 2.93 m from Lokum's flame, against a 3.0 m reach. That only holds because the flame point sits on his lantern, 0.28 m up. Measured from the paw mark it is 3.09 m, and the laundry drops out of T3, T4 and T5.
2. **T2 laundry stays out.** It is 2.54 m from a lamp with 2.5 m reach, so cottage 3 is at dawn with its washing still hanging out.
3. **T5 wall also shades the laundry.** The line to the laundry crosses the wall at z 1.07, inside its 1.0–2.6 band.
4. **T4 dawn vs evening.** Dawn and 20:00 share a lit window and smoke, so the dawn cottage and the evening cottage look alike.

Fixes, used only in the recommended set and marked in the key:
- Test the laundry at its near post (X+1.55, 1.8, 2.0).
- Start the T5 wall's z band at 1.3 m.
- Add the window-figure track (05:00–08:30).

## 3. What I saw — baseline (design values) vs recommended
**Baseline** (`baseline_sheet.jpg`; left all layers, right layer 1 only):
- **T0d, T0n (controls):** no difference between cottages ✔.
- **T1:** the middle cottage has a pale lit window, blue flowers, a sitting cat, an icy patch, a smoke wisp and no washing. The 5 cm motes read as white specks or dust. Pool light and disc are invisible. It reads "the middle one is different", not "morning".
- **T2:** small changes on the right cottage, laundry still out. The lamp is a 20 px dot. Nothing visible answers "what brought it".
- **T3:** dark window among lit ones, laundry out, cat on its back, a pale patch of light on the ground. It reads "asleep, someone left a lamp on the ground". The 60 cd little sun barely registers.
- **T4:** the dawn and evening cottages are hard to tell apart.
- **T5:** as T3. The wall reads as a stone cairn and the laundry is gone as well.
- **Layer 1 only at night:** the dark window reads "asleep", the wrong time class. I expect the `-SunturnSafe` T3 check of §6.5 to fail.

**Recommended** (`final_*.jpg`):
- **T0d, T0n:** still no difference; only Lokum himself is visible.
- **T1:** the middle cottage has a pink ground haze, 10 cm rose motes, a woman with a cup at the lit window, grey smoke from one chimney, frost, the cat at the door and no washing.
- **T2:** the right cottage shows the same morning. The lamp glass, the haze at cottage 3 and the motes around the walking tortoise are all the same pink, so colour links lamp, tortoise and house.
- **T3:** the middle cottage is lit like a sunny afternoon inside a blue dusk — the strongest picture, worth hanging.
- **T4:** three readable hours: pink-lit dawn with the woman at the window, gold midday, lamplit evening.
- **T5:** like T3, with the pot behind the wall now in shadow and its evening flowers open.

## 4. Every attempt (pictures in `previews/_explore/hour_light/explore/`)
**Day (T1):**
- **Motes ×4 (10 cm), emission 6:** rose dots that keep their colour. Kept.
- **Motes ×6, emission 12:** read as soap bubbles. Too much.
- **Ground disc 1 / 3:** invisible / a pink smear. The camera sees the yard at about 6.5°, so the disc is foreshortened about 8:1.
- **Pool light 80 / 400 cd:** no visible effect, even at 33× the design value. It never looked radioactive because it never showed.
- **Band rim 0.6 / 3:** invisible / looks like a game selection highlight (the pipe becomes a neon tube). Rejected.
- **Little sun 800 cd from the design's low dawn direction:** fully shadowed by the neighbouring cottage.
- **Little sun from the front-left, 1200 / 3000 cd, wide cone:** a spotlight on the house / a stage light with a hard-edged ellipse on the foreground.
- **New band mist 1 / 3:** "morning mist" / a fog bank. Kept at about 0.9, lowered to 0.5 m so it doesn't veil the cat.
- **Window 25 nits:** whiter; 18 nits warm is the compromise.
- **Window figure:** read instantly. Kept.
- **Combined, with/without the little sun at 800 cd (narrow cone):** the day little sun adds only a modest warm lift.

**Night (T3):**
- **Pool light 40 cd:** still "a lamp on the ground".
- **Little sun 400 cd:** the breakthrough, but the wide cone spilled onto the neighbours and left an edge.
- **Sky fill (a light disk above the pool):** adds little. Dropped.
- **Little sun 1000 cd:** washed out.
- **Little sun with a 4°/20° cone aimed at the facade:** no edge, stays on its cottage.
- **Noon little sun placed on the flame's side of the wall:** the wall's shadow lands on the pot, so T5 reads.
- **Final step:** 550 cd, foreground darkened toward the camera, soft fern band along the bottom edge, greyer daytime smoke.

**Asset fixes** (applied to both final sets):
- Tall tufts were hiding the yards.
- Style-B foreground clumps moved into the corners of this wider camera.
- Ground extended to the camera.
- Smoke was invisible at night.

## 5. Recommended values (CORE_DELTA terms)
| Cue | Day | Night |
|---|---|---|
| Motes, count | per_m 6.5, min 8, max 24, then ×1.5 (30) | 20 |
| Motes, size | 2.5 cm × day scale **4** (10 cm) | 2.5 cm × night scale **2.5** (about 6 cm) |
| Motes, emission | about **8.5 nits** (6 Blender); keep under clipping so the hue survives (the design's 25 turns rose motes white) | about **7 nits** (5 Blender) |
| Pool light (cd) | irrelevant by day | Lokum **16** (×0.6 when walking); lamps 25 |
| Pool light, colour / radius | 70 % band over `#ffb066`; reach ×1.5; shadows on | same |
| Glass | band colour, 12 nits | same |
| Ground disc | **drop** | **drop** |
| Little sun, strength | optional 800 cd (marginal) | **550 cd** at 8 m |
| Little sun, aim | pool ground centre +1.4 m toward the facade, +1.2 m up | same |
| Little sun, cone | inner 4° / outer 20° (half-angles) | same |
| Little sun, colour / direction | 50 % band over white; azimuth on the flame's side of occluders | noon toward-sun (−0.6, −0.55, 0.58), dawn (−0.8, −0.45, 0.4); daylight bands only |
| Band mist (new) | dawn/predawn pools: 3 additive soft cards, 0.5 m tall, strength 0.9 | 0.45 |
| Layer 1 additions | window figure 05:00–08:30; lit window 18 nits | same |

## 6. Proposed edits
**MECHANIC §4:**
- Make the little sun the decisive night cue for daylight-band pools (550 cd, soft 4°/20° cone aimed at the contents, flame's side of occluders), not optional dressing. Keep it under `-SunturnSafe` / low quality, or accept that night daylight pools won't read there.
- Layer 2: motes ×4 by day and ×2.5 at night, emission under clipping. White-gold noon motes read as fireflies; a more saturated day-band mote tint is untested.
- Layer 3: also note that at night, alone, the pool light reads as "a lamp on the ground".
- Remove the disc for side cameras.
- Add mist for dawn and predawn pools.
- Authoring rules: prefer additive changes over subtractive ones (a dark window reads "asleep"); where the pool's hour and the sky's hour share states, add a change that tells them apart.

**CORE_DELTA:**
- **§1.1:** day_scale 2 → 4; add night_scale, day/night nits, a little_sun block and a mist block; drop the disc; state that Lokum's flame point is his lantern (+0.28 m).
- **§4.2:** the new little-sun numbers, with an attenuation radius of at least 12 m; mist cards (`M_HourGlow`). **§4.3:** previz mote emission 25/8 → about 6/5 Blender.
- **§6:** the laundry anchor and wall z-band fixes; note T2's laundry problem; expect the layer-1 night T3 check to fail; note that about 40 % of the frame is foreground and ground-plane cues are foreshortened about 8:1.

## 7. What may not carry over to Unreal
- **Little sun:** relies on path-traced soft shadows and bounce. UE needs VSM and Lumen (it will look flatter at quality 1–2), and the attenuation radius must be at least 12 m.
- **Pool lights:** Cycles has no attenuation cutoff, so UE's will be smaller and dimmer at the edge.
- **Mist and smoke:** translucent/additive cards, not among the verified shell features; the night smoke has a faked sky-scatter glow.
- **Tone mapping:** AgX with fixed exposure here vs UE's tone curve and auto-exposure. Re-tune mote emission and little-sun candela by eye; the relative values carry over.
- **Motes:** the denoiser and DOF eat the baseline 2.5–5 cm motes (2–4 px); UE's upscaler may too.
- **Glass:** Lokum's glass is about 6 px and unreadable at this distance in any renderer.
- No light linking or other Cycles-only light tricks are used.

## 8. My prediction for strangers, and the weak points
**Predictions:**
- **1 (T3):** about 70 %+ name the middle cottage as daytime.
- **2 (T0d):** most say "no"; a few point at the tortoise.
- **3 (T1):** middle cottage, morning: 40–60 %. Others will say "magic pink fog" or "cold / winter".
- **4 (T4):** middle = midday about 60 %, left = morning 40–55 %; the full three-way answer about 30 %.
- **5 (T0n):** "no".
- **6 (T2):** right cottage, morning 30–50 %; "the lamp" as the cause 20–30 %, the tortoise less.
- **7 (T5):** the same as T3; the pot detail is noticed by only 10–20 %.

The night stills should pass. The day stills (T1/T2) are the risk, and §6.5's pass rule needs at least one day hit per tester.

**Weak points:**
- The day reading rests on state changes plus pink haze and motes, and pink haze may read as "magic" rather than "dawn".
- The final set uses my proposed data fixes, the extra window-figure track and Cycles-only mist.
- The T5 wall looks like a cairn.
- Cottage 3's smoke is weak against the pale backdrop in T2.
- The noon backdrop stays pale.
- About 40 % of the frame is foreground lawn.
- Showing T3 first may prime testers.
- My guesses are guesses; I know the answer, so I am biased.

## 9. FINDINGS.md content (to save as `pipeline/_explore/hour_light/FINDINGS.md`)
Sections 1–8 above are the findings, in the order the brief asked for:
1. What was built and how to run it.
2. Resolver data problems and fixes.
3. Per-frame baseline vs recommended.
4. Every attempt with its picture.
5. Recommended values.
6. Proposed edits to MECHANIC §4 and CORE_DELTA §1.1, §4, §6.
7. Cycles-only dependencies.
8. Predictions and weak points.

Reproduce:
- Recommended: `nice -n 5 /opt/sunturn/venv/bin/python render.py --cfgfile recommended.json --res 1600x900 --spp 64 --tag final`
- Baseline: the same command without `--cfgfile`.
- Build is about 15 s. A frame takes 40–60 s at 960×540 / 20 spp and about 4 min at 1600×900 / 64 spp.

## Blind test
- **Blind folder:** `/tmp/sunturn-hourlight-blind/round1/` holds only `1.jpg`–`7.jpg` = T3, T0d, T1, T4, T0n, T2, T5. They are unlabelled 1600×900 and checked byte-identical to the final stills.
- **Key:** `/tmp/sunturn-hourlight-blind/round1_key.json` (outside the blind folder). For each picture: frame, sky time class, whether a part is at another time, which part in plain words, the time class there (each part for T4), what brought it, and the evidence. It also records the treatment and the data fixes.

Files are in `/home/user/myfirst2dgame/previews/_explore/hour_light/`:
- final_T0d.jpg
- final_T1.jpg
- final_T2.jpg
- final_T0n.jpg
- final_T3.jpg
- final_T4.jpg
- final_T5.jpg
- final_layer1_T0d.jpg … final_layer1_T5.jpg (same seven frames, layer 1 only)
- baseline_sheet.jpg
- final_sheet.jpg
- explore/ (the attempt sheets and crops)
