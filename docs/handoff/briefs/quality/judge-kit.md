# Brief: the JUDGE KIT — one shared library that lets agents see frames, motion, effects and sound they cannot watch or hear

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief ("I should not have to say
this kind of thing; fill the gaps yourself, for an AAA game"). You are a senior tools engineer (Python, image and
signal analysis) on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults (Unreal Engine 5 shell, portable C++
core, Blender previz). Gap plan row Q01, rank 1. A real, multi-hour job; say how big each step is before you start it.

## Why
Agents cannot watch motion or hear sound, so until now "it moves beautifully" or "it reads at night" has been the
author's word. Ten discipline audits each asked for their own instruments (eleven packages, ≈ 35 cost points of
overlapping strips, sheets and blind viewers). The critics, unanimously: build **one** library with one strip engine,
one sheet format and one blind-viewer protocol, and plug each discipline's meters into it — and build it only as far
as wave 1 needs. Every finished-or-not decision in `docs/QUALITY_BAR.md` (§0 point 2) runs through this kit.

## Read first
1. `docs/QUALITY_BAR.md` — all of it: each statement you can measure names its meter here.
2. `docs/quality/GAP_PLAN.md` (row Q01 and "What was merged").
3. The tool sections of the eleven merged packages, for the meters they need: `docs/quality/art-environment.md` WP1
   and WP16; `characters-creatures.md` P5; `animation-acting.md` P2; `camera-cinematics.md` P3; `audio.md` P3;
   `vfx-atmosphere.md` FX1; `narrative-localisation.md` N-02 and N-07; `design-ux-accessibility.md` DX1;
   `identity-presentation.md` ID-1.
4. What exists and must be reused, not rewritten: `pipeline/previz/kf1/measure.py` (OKLab, regions, thin-lens);
   `pipeline/charmotion/measure.py` and `stick.py` (motion measures on core dumps); `pipeline/audio/qa.py` and
   `analysis.py` (loudness, true peak, pitch); `pipeline/_explore/hour_light/blind.py` and `BLIND_ROUND1.md` (the
   blind-viewer protocol); `pipeline/character/` (boards, OKLCh palette checks). Copy what you need into the kit;
   never edit another team's module while it runs.

## Where you write (and nowhere else)
`pipeline/judge/**` (the library and its CLI), `pipeline/tests/test_judge*.py`, `previews/judge/**` (sample sheets),
`docs/quality/JUDGE_KIT.md` (how to use it; Turkish summary first). Scratch under `/tmp/sunturn-judge/`.

## Deliver
**Core (build all):**
1. `judge.sheet` — one sheet format: a titled JPEG with panels and a JSON beside it (`*_report.jpg/.json`), pass/fail
   lines in red/green against thresholds read from `pipeline/judge/thresholds.json` (each threshold cites its
   QUALITY_BAR id; values marked [P] are starting values the golden slice will recalibrate).
2. `judge.strip` — the one strip engine: N frames at fixed dt from (a) an image sequence, (b) a video, (c) a core
   frame dump; contact sheet, onion-skin, silhouette row at 194 px and 40 px, spacing chart (tracked points per
   frame), a timing bar with event markers.
3. `judge.blind` — the blind-viewer protocol generalised: anonymised and shuffled sheets in a neutral scratch folder
   (no path or file name that names the game or the test), fixed open questions in Turkish and English, banned-word
   lists per discipline (karaltı: *canavar, yaratık, hayalet…*; motion: *cute, warrior*; effects: *fireflies, magic,
   glitter*), a scorer, verbatim answers stored. Viewers are fresh agents (Agent tool, type `Explore`).

**Plug-ins for wave 1 (build these; list the rest as stubs with their source package):**
4. `frame` — art WP1: 160 px five-value thumbnail, OKLab L histogram with mean/p5/p98, row and column bands,
   chroma heat map, largest 30° hue-band share, detail-density map with rest/detail %, dead-band detector, sky-vs-wall
   check, screen-width strip; the 320 px legibility crop. (QUALITY_BAR A-1…A-4)
5. `fx` — vfx FX1: flicker meter (luminance over time, spectrum, correlation of two regions), six-pixel downsample
   sheet ("flame or bulb, which band"), pop meter, flash meter (≤ 3 large-area flashes/s). (FX-1, FX-2, FX-8)
6. `motion` — anim P2 meters on core dumps: foot drift per contact, pop detector, spring frequency / settle swings /
   residual, pelvis bob and head lag, left/right twin correlation, penetration counts against capsules. (M-1…M-5)
7. `audio` — audio P3: capture report (loudness curves under an event timeline, LRA, true peak), repeat detector,
   phrase verifier against MusicXML intervals, and the owner's offline blind A/B page `listen.html` (Turkish first).
   (S-1…S-4, S-9)
8. `ux` — DX1: text body-height meter on UI dumps, contrast meter over a real render, colour-vision sheet and band
   ΔE00 matrix (cross-side pairs highlighted), binding lint. (U-3…U-5)
9. `text` — N-02 essentials: lines, words, syllables, voice seconds, banned words, Turkish typography lint,
   retired-frame strings, loc key parity. (N-3, N-8)

**Later plug-ins (stub + one-paragraph spec each, not built now):** camera (frame-position plot, exposure over time,
temporal ghosts), identity (size ladder, brand wall, store mock, micro-trailer), beat strips (N-07 renderer),
character lineup/confusion matrix.

10. `docs/quality/JUDGE_KIT.md`: one command per tool, what it proves, its planted-fault test, its limits.

## Conditions
- Python `/opt/sunturn/venv/bin/python` (numpy, scipy, pillow, soundfile, bpy). No new network dependency unless it is
  a pip package with a permissive licence; record it.
- The machine has 4 cores shared with renders and builds tonight: `nice -n 10`, at most two threads, never start a
  render; leave nothing running.
- Look at every sheet you produce (open it with Read). A sheet you have not looked at is not delivered.
- No state-changing git command. Never put the owner's or the project's name, or the game's titles, into any outside
  service. Sunturn is original: no layout copied from another studio's tool.

## Done means
- Run on `previews/kf1/pass_10_A.jpg` and `pass_10_B.jpg`, `frame` reports the faults the art audit measured (A: dead
  lower band; B: one hue band > 85 %, sky brighter than walls) and run on a clean synthetic image it reports none.
- Every plug-in catches its planted fault: a 2 Hz sinusoid is reported as 2 Hz; a 5 Hz strobe fails the flash meter; a
  planted 100 mm pop and a sliding foot fail; a −23 LUFS tone measures −23 ± 0.2; a looped 30 s bed is flagged; a 20 px
  label and a 3:1 label fail; the predawn/blue pair is flagged; the pad X/X and keyboard J/J conflicts in
  `Core/st_ui.cpp` are reported.
- One blind round has been run through `judge.blind` on KF1 A (five viewers) and its answers are filed in
  `previews/judge/blind_kf1/`.
- ≥ 30 unit tests green in `pipeline/tests/test_judge*.py`; the full test run takes < 2 minutes.

## Final answer (plain text, complete — it is saved as your report)
The commands; each tool's planted-fault result; the KF1 A/B reports in five lines each (what the numbers say, as an
art director would read them); the blind round's answers summarised; what is stubbed and which package will build it;
what you could not check.
