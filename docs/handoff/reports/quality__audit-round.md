# Report: the quality audit (workflow `sunturn-quality-bar`: 10 discipline audits, 2 rounds of 3 completeness critics, gap-fill, synthesis), 2026-11-27/28

Nineteen Opus agents. The chief of staff's final report, unchanged. Signed: `docs/design/DIRECTOR_NOTES.md` §13.

---

QUALITY BAR, GAP PLAN, 15 BRIEFS, OWNER SUMMARY — report (2026-11-27, night)

I wrote 18 files:
- /home/user/myfirst2dgame/docs/QUALITY_BAR.md (binding; about 5,600 words)
- /home/user/myfirst2dgame/docs/quality/GAP_PLAN.md (about 6,600 words)
- /home/user/myfirst2dgame/docs/quality/OZET_KALITE_TR.md (two pages, in Turkish)
- 15 briefs in /home/user/myfirst2dgame/docs/handoff/briefs/quality/

I wrote nothing else and ran no git command. The working tree also shows changes from other agents that are running now (feel lab, character, sky). I did not touch them.

THE BAR IN TWENTY LINES
1. "Finished" means the thing has been seen, heard or played where the player will meet it. A picture counts in the engine frame, not the Blender frame. A sound counts once a human has heard an engine capture. A feel counts once the owner has had it in his hands.
2. It has passed the shared judge kit and blind viewers. An author's word is not enough.
3. Once the golden slice exists, everything is shown beside it, and the meters take their pass marks from it.
4. It holds at game size (Lale ≈ 194 px, a wick flame ≈ 6 px), at 320 px wide and, where the game shows it close, up close.
5. It belongs to one game: only light has colour, the year is 2004, and the tone is adult and dry, never cozy or horror. Nothing of the retired world journey or storybook look remains. It is registered, licensed and within budget.
6. The only thing that may be shown to the owner unfinished is a working tool, and only if it is labelled "kroki / test".
7. §0b is the game-wide refuse list: placeholders, signals of a children's game, reward machinery, killing and horror, explaining, studio-scale tools, cultural falseness and hype.
8. §0c is the do-not-fix list. Our own fixes must not sand these away: Lokum is slow and never carried; there is no HUD; the 2004 mourning calendar stays; the stopped tower is never skipped; the town's humour stays; one household refuses; there is no death; the grandfather's voice is human; hour bands are told apart by shape and drift before hue.
9. §1 Play is a new section, because the critics found nobody owned it. The owner scores every build (any score under 6 opens a tuning task). A street must pass a flow meter and score ≥ 7 before art dresses it.
10. Play also requires: evenings escalate and mornings surprise; reunions differ as play; the karaltı's hour is worked out from morning clues; rule load is counted; dead time is ≤ 25 %; the town changes after each reunion; the finale is played by her hand.
11. Art: a colour script; never monochrome; layers step in value; a coded material library; every surface worn; real 2004 signs; three layers of detail in every screen-width; sets built so light does not leak; one sign-off sheet per scene.
12. Characters: every person identified from a silhouette at game size. Karaltı: a "person" word ≥ 4/5, never a "monster" word. Lokum passes a Testudo graeca checklist with ≤ 5 mm foot slide. Gates G0–G5 before anyone is shown.
13. Motion: feet drift ≤ 5 mm; no pops over 15 mm; input beats animation; air poses follow vertical speed; springs within ±15 % of design and the same at any frame rate; her body follows the mourning arc; a gate before anyone sees a clip.
14. Camera: one canon (21 m, 24.7°, 64 mm, f/1.4); the follow camera's lead is separate from its lag, with platform snap; manual exposure; previz and engine within 0.03 L; a ceiling on how fast brightness may rise; no banding; a shot card per shot.
15. Audio: no storybook timbre or reward sound; one theme (the tower chime, as notation, never heard whole before the finale); the town is a clock; fire has a voice per state; iron within ±5 cents; ezan only as a real licensed recording; −24 LUFS; every shipped sound heard by a human.
16. Effects: fire reads as fire at 6 px, flame not bulb ≥ 4/5; light, flame and sound flicker from one signal; the pool's source is visible; motes read as dust and never as fireflies; the picture's pool matches the rule's pool within 5 px; the night comes off a karaltı like dust; the core decides every effect and effects never change outcomes.
17. Narrative: ≤ 6 shivers; ≥ 8 kinds of cost; relief and at least one refusal; one canon checker with zero contradictions; secrets legible or reachable; native and sensitivity readers; captions; both languages everywhere.
18. Interface and accessibility: control within 60 s; ≤ 2 minutes lost at any quit; text ≥ 26 px; contrast 4.5:1; glyphs come from the live bindings; hours separable without hue; full options; errors handled in Turkish; quiet verbs.
19. Technology and production: 0 crashes in 30 runs; p99 frame time ≤ 16.9 ms; no hitch over 25 ms; render interpolation; a Shipping zip that opens from a Turkish path; atomic saves; a gate on every push; pinned tools; at most 8 packages in progress; at most 3 owner decisions a week.
20. Identity: one spelling, GÜNDÖNDÜ · SUNTURN; a voice lint; one key image (the cover from LALE.md); a live menu scene; only EB Garamond ships; engine-only screenshots and trailers; a store page, demo and rating before any public build.

TOP TWENTY (rank · id · impact / cost · state)
1. Q01 judge-kit · 10/6 · not started; parts exist (measure.py, charmotion measure, qa.py, blind.py)
2. Q02 flame-book · 10/5 · not started
3. Q04 image-stack (absorbs cam-canon and kf1-camera-notes) · 10/7 · not started; its ground-band fix is partly covered by kf1_round2.md
4. Q10 audio-direction-and-theme · 10/12 · not started
5. Q06 karalti-team · 10/12 · not started
6. Q08 lale-body (springs, one clip list, locomotion) · 10/13 · partly covered by lale_motion_rnd.md, which is running
7. Q09 evening-lane (AD-01, AD-02, AD-03) · 10/13 · not started; waits for the feel lab's phase A gate
8. Q03 hour-look-2 · 10/5 · not started
9. Q12 story-spine (canon, structure, household count, finale design) · 10/10 · not started; the Saatli design is running
10. Q13 play-content-books (AD-04, AD-05, AD-06, AD-10, AD-37) · 10/18 · not started; waits for the Saatli synthesis
11. Q11 m0-ship-proof · 10/11 · not started
12. Q05 follow-camera-v2 · 9/5 · not started; starts after core integration lands
13. Q07 lokum · 9/12 · not started
14. Q14 colour-script · 10/3 now, plus 4 later · not started
15. Q15 show-tomorrow-card · 9/1 · not started
16. AD-29 + ID-4 purge (one game only; font migration) · 9/4 · not started
17. AD-53 golden slice · 10/6 for assembly · a milestone; it is the gate that closes wave 2
18. core-motion-runtime · 10/7 · not started
19. wired-shell + render-interp · 10/5 · partly running inside task 9
20. character-profile-gates · 9/5 · not started

KF1 finishing is partly covered by kf1_round2.md (running). The vistas, Lale's design, the feel lab, the core integration and the Saatli design are running tonight and are listed as wave 0.

WAVES IN TEN LINES
1. Wave 0 is what is already running: KF1 round 2, vistas, Saatli design, Lale's design and boards, the motion test, feel lab 0+A, core integration. They hold the machine's render and build slots tonight.
2. Wave 1, shift A (tonight; desk work and light CPU): Q01, Q10 (direction, triage, the KF1 sound sketch first), Q11 (with the PC helper), Q12, Q06 phase 1 on paper, Q07 phase 1 (the generation prompts go to the PC queue), Q15.
3. Wave 1, shift B (as render slots free; at most two renders, two threads each): Q02 then Q03, Q14, Q08 parts A and B. Shift C (as the build slot frees): Q05, Q04, Q13, the AD-29 purge.
4. After wave 1 the owner holds a card and his first double-click zip. He hears 05:17 in Saatli and the tower chime. He sees every flame, the new hour-light, KF1 from the engine beside Blender, the karaltı's first looks, Lokum as a true tortoise, the braid and coat in slow motion, and the colour strip.
5. Wave 1 gate: the judge kit catches its planted faults; flame not bulb ≥ 4/5; pool source named ≥ 4/5 with 0/5 "fireflies"; the engine image passes C-6; the owner has given verdicts on the sound sketch and the chime; the music licence verdict is written; the zip opened on his PC; the household count is chosen.
6. Wave 1 cost: about 100 agent-hours and 3–4 PC rounds, which is 3–4 nights with the render queue, not one.
7. Wave 2 (2–3 weeks): the golden slice. Body, engine wiring, feel (the greybox lane in the owner's hands in week 1, then the tuning panel), sound (iron with rumble, foley, street beds), picture (evening effects, seam, hour marks for colour-blind players, dark-room comfort). About 130 agent-hours and 8–10 PC rounds; the PC rounds set the pace.
8. Wave 2 gate: the owner and two strangers play 90–120 s and nobody says "unfinished"; the owner scores ≥ 7; 0 hitches over 25 ms; the meters take their pass marks from the slice.
9. Wave 3 (5–6 weeks, milestone M3): the vertical slice, with two households, a reunion directed, the first hour tested on humans, the finale built, the workshop, the notebook rewritten, options. About 250 agent-hours and 15 PC rounds. Gate: a friend plays the zip without help and 5 new humans meet the first-hour measures.
10. Later (M4–M6): the remaining households at the chosen count, voice recording after text lock, the identity set made from the slices, polish at 25 % or more of the schedule. Photo mode, streaming, pipeline scale and HDR wait until measured need appears or until after version 1.

THE FIFTEEN BRIEFS (all in /home/user/myfirst2dgame/docs/handoff/briefs/quality/)
judge-kit.md, flame-book.md, hour-look-2.md, image-stack.md, follow-camera-v2.md, karalti-team.md, lokum.md, lale-body.md, evening-lane.md, audio-direction-and-theme.md, m0-ship-proof.md, story-spine.md, play-content-books.md, colour-script.md, show-tomorrow-card.md

Each one has why, read first, where you write, deliver, conditions, done means and final answer, and cites the QUALITY_BAR statement ids. Each names its write paths so it does not collide with running work. Core-header edits are written as patch requests while the core integration runs. Every render brief obeys the slot limit.

QUESTIONS FOR THE OWNER (OZET_KALITE_TR.md; if he does not answer, the recommendation stands)
This week:
1. Should all of version 1 happen in Saatli? Recommendation: yes.
2. Six households finished first, with the other six as stretch? Recommendation: yes.
3. Should a human actor voice the grandfather (money)? Recommendation: yes; the generated voice is used only for casting tests.
Later:
4. A small budget for a Turkish musician to read and approve the theme, then 2–3 players to record it? Recommendation: yes.
5. A small budget for paid readers (an Aegean reader over 60, sensitivity readers) and five first-time players? Recommendation: yes.
6. A human typographer or painter for the logo and key art? Recommendation: not now; ask again at M4.
Two requests for information, not decisions: which ElevenLabs plan the audio was made under, plus fixing the key header to xi-api-key; and whether a weaker second Windows PC exists.

WHAT I MERGED OR DROPPED, AND WHY
The audits and addenda hold 214 packages; I merged them into 107 rows.
- Eleven judging-tool packages became one judge kit (Q01), because all three critics asked for it twice and the tools overlap by about 35 cost points.
- Five parity, capture and regression packages became one harness and nightly, because PC rounds are the bottleneck.
- The karaltı is one strike team (4 packages into Q06) and Lokum is one package (3 into Q07), so look, motion and sound are designed together.
- Springs, anim-bible and locomotion are one Lale body (Q08); AD-01, AD-02 and AD-03 are one evening lane (Q09).
- Audio direction, triage, the KF1 sound sketch, asset formats and the theme are one audio direction (Q10).
- M0 shipping, the legal ledger, CI, the LFS policy, pins, the archive, the bug-ledger seed and the PC queue are one package (Q11).
- Canon, structure, content budget and the finale's design are one story spine (Q12). AD-04, AD-05, AD-06, AD-10 and AD-37 are one set of content books (Q13).
- Settings (7 packages), input (2), saves (2), credits and shipping words (6), capture and trailer (4) are one row each.
- Scene-gate, shot-review and dressing-ledger became one sign-off sheet per scene, because seven documents per scene is bureaucracy.
- The production paperwork is covered by the plan itself: GAP_PLAN is the ranked backlog with a ceiling of 8 packages in progress; QUALITY_BAR §0c is the do-not-fix list; the owner's questions are the first decision card.
- The 40-day weather simulation became an authored weather table. close-faces is limited to the few close shots. The townsfolk kit and the animals are re-costed at the household count (cat, pigeons and dogs first).
- Postponed:
  - Photo mode: until after version 1.
  - Town streaming and the 600-asset pipeline: until a measurement shows they are needed.
  - Key art, posters, trailer, mood reel and store page: M4, made from the golden slice so they are not made twice.
  - Far figures: folded into the vista round.
  - Small life: folded into animals and the air kit.
- The pad X / keyboard J double bindings are flagged as a one-hour fix for the core integrator tonight, not a package.

WHAT I COULD NOT CHECK
- I ran no tool and listened to no sound.
- I looked at KF1_A.jpg, KF1_B.jpg, the UI contact sheet and the eight Lale candidates. They match the audits: A has an empty dark lower band and pinpoint motes; B is one blue with a box town and a centred tower; the UI sits on a storybook skyline titled with the journey chapters; the candidates are A-pose models, not for showing. I did not open the motion film or the PC captures.
- I read the bar, audit and refuse sections of the audits, the packages I briefed, and both addenda in full. I read the other package texts only from their summaries.
- The Saatli synthesis is not on disk, so the rows that depend on it are marked.
- Merged costs and the agent-hour-to-quota estimate are my estimates, not measurements.
- Which running workflows finish tonight is unknown, so the start of wave 1's shifts B and C depends on them.

