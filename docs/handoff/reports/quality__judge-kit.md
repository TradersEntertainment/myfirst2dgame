# JUDGE-KIT (Q01): kapanış raporu · close-out report

*2026-11-28. Brief: `docs/handoff/briefs/quality/judge-kit.md`. The first report is in the brief's chat return;
this report closes the reviewer's eight findings.*

## Türkçe özet (beş satır)

1. Sekiz bulgunun yedisi düzeltildi ve teste bağlandı. Kare raporu artık KF1 A'nın boş sokağını elle çizilmiş bölge olmadan da ölü bant olarak buluyor ([8, 9]). Ayrıca 320 pikselde Lale'yi, havuzu ve pencereyi ölçüyor (B'de Lale yeterince ayrılmıyor: 0.072 < 0.08) ve "ışık karedeki en doygun şey" kuralını sınıyor.
2. Hareket ölçeri örgüyü artık başın çerçevesinde ölçüyor: animatörün dökümünde 0.491 Hz, 35.4°, 2 yarım salınım çıkıyor. Bu, animatörün kendi aracıyla aynı sonuç (0.492 / 35.4 / 2). Ayak, sıçrama ve içe girme sayıları da animatörün sayılarıyla eşleşiyor; kalan farklar açıklandı ve testlere bağlandı.
3. Kör puanlayıcı artık bütün sözcükle sayıyor ("kızıl" kız sayılmıyor, "Akşam saati" saat sayılmıyor) ve olumsuz cümleyi ayırıyor ("çocuklar için değil" yasaklı sayılmıyor). Bölüm 1 ile Bölüm 2'yi ayrı sayıyor ve geçme çizgileri var (kadın ≥ 4/5, adam ≤ 1/5), yani sayfa düşebiliyor.
4. Yapılmayan tek iş beş izleyicilik KF1 A kör turu. Bu oturumda da yeni ajan açma aracı yok. Paket hazır; turu yönetmen çalıştıracak (aşağıda adım adım).
5. 74 birim testi yeşil (yaklaşık 18 s), öz-sınama 30 durumda 0 hata verdi. Bilgisayara gidecek brief yok.

---

## 1. What exists and where

| What | Where |
|---|---|
| Library and CLI (`python -m judge …`) | `pipeline/judge/` (sheet, strip, frames, frame, fx, motion, audio, ux, text, blind, synth, selftest, stubs; `thresholds.json`, `text_rules.json`, `ux_contexts.json`) |
| Stored regression dumps (new) | `pipeline/judge/fixtures/core_step_braid.json.gz` (core step dump, chains and parents, t ≥ 1.4 s); `pipeline/judge/fixtures/keyed_proto_body.json.gz` (keyed sequence, root/pelvis/head/hands/feet/balls) |
| Tests | `pipeline/tests/test_judge.py`, `pipeline/tests/test_judge_meters.py` (74 tests) |
| Usage document (Turkish summary first) | `docs/quality/JUDGE_KIT.md` |
| KF1 frame reports | `previews/judge/kf1/`: `KF1_A_report`, `KF1_B_report` (the finals, with focal regions: `regions_KF1_A.json`, `regions_KF1_B.json`), `pass_10_A_report`, `pass_10_B_report` (regions_A / regions_B) |
| Sample sheets | `previews/judge/samples/` (the motion, text and town-hush sheets were regenerated tonight and opened) |
| Blind packet (not run) | `previews/judge/blind_kf1/`: `PROMPT.txt`, `RUN.md`, `key.json`, `intent.json` (now with questions and pass marks), `answers/` (empty); the picture is in `/tmp/v280b03/1.jpg` |

Commands (from `pipeline/`, `/opt/sunturn/venv/bin/python -m judge …`, under `nice -n 10`, `OMP_NUM_THREADS=2`):
- `frame IMG --out P [--regions r.json]`
- `strip …`
- `fx flicker|flash|pop|sixpx …`
- `motion DUMP --out P [--settle-dump D --t-stop S --design chain=Hz …] [--window t0,t1 …]`
- `audio report|repeat|phrase|listen …`
- `ux text|contrast|cvd|bands|bindings …`
- `text notebook|loc …`
- `blind prepare|score …`
- `selftest`
- `stubs`

## 2. Done-means items: status and how each was checked

| Done-means item | Status | How it was checked |
|---|---|---|
| `frame` reports the audit's faults on pass_10_A/B, and none on a clean synthetic frame | holds | **A:** dead tenths [8, 9] with and without a regions file. The final KF1_A.jpg with no regions file also gives [8, 9]; that run is a test and a self-test case. **B:** hue band 0.989; sky − wall +0.015 (pass_10_B, regions) and +0.031 (KF1_B, estimated). Clean synthetic: no failures (test and self-test). |
| Every plug-in catches its planted fault | holds | Self-test: 30 cases, 0 wrong (run tonight, output read). Results: 2 Hz → 2.000 Hz; 5 Hz strobe fails; 100 mm pop reads 99.6 mm; sliding foot fails; −23 LUFS tone reads −23.00; looped 30 s bed flagged; 20 px and 3:1 labels fail; predawn/blue flagged; X/X and J/J reported on the old glyph table. |
| One blind round through `judge.blind` on KF1 A, five viewers, answers filed | **does not hold** | `answers/` is empty. ToolSearch for agent / subagent / explore again finds no Agent tool in this session (it found only the task-list tools). |
| ≥ 30 unit tests green, run < 2 min | holds | `python -m unittest tests.test_judge tests.test_judge_meters`: 74 tests, OK, 16.8–21.5 s (three runs tonight). |

## 3. Findings: one line each

1. **Blind round not run (breaks):** confirmed and **not fixable here**. There is still no Agent tool. I fixed the scorer first, as the finding asks (finding 4). The packet is current: `intent.json` and `key.json` were updated, and `/tmp/v280b03/1.jpg` still exists. If /tmp is cleared, `key.json` → "command" re-prepares the packet. The director runs it; the steps are in §6.
2. **Sky estimate swallowed the street (breaks):** reproduced (KF1_A without regions: 47 % "sky", 0 dead tenths) and fixed.
   - `auto_sky` now keeps, per column, only the unbroken top-edge run that is smooth at composition scale and at fine scale (fine texture < 0.0035: sky 0.002, cobbles 0.005–0.007). It must also show a small vertical gradient, sit within 0.05 L of the top rows, and never fall below 0.6 of the height.
   - The wall estimate skips blocks above the skyline.
   - The dead-band check always judges the lower four tenths. In the upper six it exempts the regions-file sky together with the estimated sky. This also ends the false "tenth 0 dead" on B with its hand regions.
   - Results: KF1_A no regions → [8, 9], sky 0 %; pass_10_A → [8, 9]; KF1_B → no dead band, sky 25 %, sky − wall +0.031, fail.
   - Tests: `test_kf1_A_final_without_regions_finds_dead_lower_band`, `…KF1_B…`, `test_estimated_sky_never_below_six_tenths`, plus self-test `frame_kf1A_noregions`.
3. **Braid read 1.695 Hz instead of 0.49 Hz (breaks):** reproduced and fixed.
   - The cause was the "regenerated" dump: the `m_step.json` on disk is the limit-fix tool's dump (1.31 Hz). I re-made the core step dump with the animator's own tool and script; charmotion reads it 0.492 / 35.4° / 2.
   - The kit now measures the tip in the parent's frame (`tip_angle_parent`: head for braid and strands, pelvis for coat, spine_02 for bag; the last bone's own axis). It takes the period from interpolated same-direction zero crossings, with 1 % hysteresis against float noise. Extrema ≥ 20 % of the first swing, one per lobe, serve only as a cross-check.
   - On that dump the kit reads braid **0.491 Hz, 35.4°, 2** and strands 2.19–2.20 Hz (charmotion 2.12–2.19).
   - Tests: the stored fixture expects 0.49 ± 0.05 Hz; self-test case `motion_core_braid`. The sample sheet now carries all spring rows.
4. **The blind scorer counted substrings (wrong):** reproduced with the reviewer's exact sentences, and fixed.
   - Matching is now on whole words with a Turkish / English ending list, after ı/i, ü/u, ö/o folding. `x=` means exact; `x{a,b}` allows only those endings.
   - A negator in the same clause, within 3 words, cancels a hit. Answers are split by question number, and each intent is counted only on its own questions, Part 1 and Part 2 apart.
   - "saat" is dropped as a clock cue: clock face, wall clock, kadran, duvar saati, saat kulesi … are used instead. The woman intent skips clauses that name a window or balcony.
   - New pass marks in `thresholds.json`: `blind.woman_part1` ≥ 0.8 [P], `blind.man_any` ≤ 0.2 [P], `blind.adult_any` ≥ 0.8 [P], `blind.banned_viewers` = 0.
   - Planted answer: woman 0, clock 0, window 0, man 1, banned 0. Five "man in a hat / cute cartoon / kids" answers fail all four marks.
   - Four new tests. The old test that expected "canavarı değil" to count was changed to expect it negated.
5. **320 px legibility, light chroma and detail-on-focal were drawn, not measured (weak):** fixed.
   - New regions keys: `focal` (with polarity), `play` and `light`.
   - New checks: `frame.focal_dL_320` ≥ 0.08 [P], measured on the 320 px frame as the region's p10 or p90 against a ring around it; `frame.light_chroma_ratio` ≥ 1 (the light's p99 chroma against the p99 elsewhere; the light is estimated when it is not given); `frame.focal_detail_ratio` ≥ 1.2 [P].
   - **KF1_A:** pool 0.749, Lale 0.088 (just passes), story window 0.162, light 1.47, detail on focal + play 1.41.
   - **KF1_B:** Lale **0.072, fail**, pool 0.726, window 0.130, light 1.20, focal detail 1.63.
   - The strangers' "dark blue rectangle" remains a blind-viewer question: the kit has no global "reads at thumbnail" mark.
6. **Held names failed as retired (wrong):** confirmed against STORY_V3 lines 333–334 and fixed.
   - `retired_frame` (fail) now holds Mercek, Kartpostal, Mavi Saat, Grandpa and Test Garden.
   - The new `held_for_later_towns` (warn, not counted) holds Kapadokya, Hıdır, Mansur, Japonya, Shōkei, Cemal, Sayyid, Jiří and Ladislav. Nil, Prag, Kuzey and Marta collide with ordinary text and are left out; Věra is left out because her coat was re-homed.
   - NOTEBOOK.md now has 0 banned or retired hits and 17 held warnings. The loc file still has its 7 retired strings.
   - Test: `test_names_held_for_later_towns_warn_only`.
7. **Foot and pop numbers only partly matched (weak):** verified and aligned.
   - Contact threshold: 4.5 cm → 5 cm, which is charmotion's code value (its docstring says 4.5). The worst walk contact now reads **11.2 mm at 1.542 s**, the same as the animator.
   - Drift is still X and Z, so the strike foot reads 28.2 mm against charmotion's 8.6 mm (sideways slide). This is documented.
   - Pops: the kit's "step minus local trend" (405.4 mm) stays the check. Charmotion's raw ±15-frame jump now sits beside it (435.7 mm, identical on all 7 changes).
   - `--window` gives windowed penetrations: 104 run and 81 jump, equal to charmotion.
   - Head lag: a synthetic 50 / 100 ms lag reads 50 / 100 ms. The core's 0 ms is real (head − pelvis height varies 0.7 mm in the walk).
   - Tests: agreement within 10 % on the stored dump, a head-lag test, and windowed penetrations against `charmotion.proto`.
8. **A bed got almost no verdict (polish):** fixed.
   - `audio report --kind bed` now checks `audio.bed_lufs` −24 ± 2 [P]. The source is the ambience file target already in use (audio.md §2 row 21); the audio-direction package replaces it when it lands.
   - It also checks the file's own loop length ≥ 120 s. Town hush: −24.0 passes, 27.4 s fails. Lantern loop: −26.4 and 8.7 s, both fail.
   - JUDGE_KIT.md now says the sound files live in `Sunturn/SourceAssets/audio/`.
   - Test: `test_bed_report_judges_loop_length_and_loudness`.

## 4. What is unverified

- **The blind round itself:** no answers exist, so the new scorer has only been run on planted answers. Weak points:
  - Viewers receive the whole prompt in one message, so "unprompted" depends on them answering Part 1 first.
  - A pronoun ("she") counts as naming a woman.
  - Clause splitting and the 3-word negation window can miss unusual phrasing.
- **The core braid's frequency is ill-defined:** its half periods are 0.58 s and 1.45 s, and the 0.49 Hz rests on a slow third crossing (a creep of about 3°). The first two crossings alone would say 0.85 Hz. The kit follows charmotion's definition and prints the half periods so a reader sees this.
- **No frequency for the coat chains** on tonight's core: they never swing back through rest (n/a, not pass). Charmotion's 0.8–1.0 Hz for them came from crossings at noise level.
- **Focal regions, play bands and the light rectangle are hand-drawn**, as is the wall in the regions files. The estimated wall is still crude.
- **[P] values chosen by me:** 0.08 L at 320 px, the 1.2 detail ratio, the 0.0035 sky fine-texture cut, the blind marks and the bed window.
- **No global thumbnail-legibility number.**
- **Unchanged from the first report:** `listen.html` was never opened in a browser; there is no frame-rate parity; bells are pitched on the strongest partial; the flash meter is approximate.

## 5. Next phase

The brief has no numbered phases. What comes next for this package:
1. The director runs the KF1 A blind round and files `answers/V1–V5.txt`.
2. Then `judge blind score`, and recalibrate the [P] blind marks if needed.
3. The stub plug-ins are built by their owning packages (`judge/stubs.py`).
4. When engine captures exist, the parity harness (Blender against engine at the same core step) is the first job that needs the PC.

## 6. PC-round brief files to send

**None.** Nothing in this package needs the owner's PC yet.

For the director (not the PC), to finish the blind round:
1. From a session that has the Agent tool, start five fresh agents of type `Explore`, one per viewer.
2. Give each the text of `previews/judge/blind_kf1/PROMPT.txt` verbatim. It points at `/tmp/v280b03`. If that folder is gone, re-prepare it with the command in `key.json` → "command" and use the new PROMPT.txt.
3. Paste each answer verbatim into `previews/judge/blind_kf1/answers/V1.txt` … `V5.txt`.
4. Run `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1`.
5. Read `blind_report.jpg` together with the quoted clauses.
6. Delete `/tmp/v280b03`.
