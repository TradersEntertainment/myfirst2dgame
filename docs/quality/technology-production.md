# Teknoloji ve Prodüksiyon — kalite çıtası, denetim, iş paketleri
# Technology and production: the bar, the audit and the work packages

Written 2026-11-27, late at night, by the technical director and producer of the quality audit (workflow
`sunturn-quality-bar`). Scope: whether Gündöndü becomes a **finished, shippable, stable product**. That covers the
engine side beyond the probe, performance, the packaged build, automated testing, the asset pipeline at scale,
licences, source control, the schedule and the owner's own hands. Other directors own the picture, the motion
and the sound; this file owns the machine that carries them to a stranger's PC.

**Sahibi için beş satır (Türkçe önce):**
1. Çekirdek sağlam: 277 test altı derleyicide geçiyor ve MSVC her dosyayı kabul etti. Ama Unreal tarafı hâlâ bir
   *deneme düzeneği*: oyunun gerçek döngüsü (çekirdek → motor) henüz bağlanmadı ve paketlenmiş bir `.exe` hiç yapılmadı.
2. En büyük teknik risk görüntü değil. Kimsenin denemediği şeyler risk: paketleme, ilk açılıştaki shader takılmaları,
   144 Hz ekranda titreme, kayıt dosyası ve orta seviye bir PC.
3. **Bir hukuki risk bulundu:** 11 müzik parçası ElevenLabs Music ile yapıldı. Bu modelin şartları satılan oyunlarda
   ("Studio Game") kullanımı, Enterprise dışındaki planlarda hariç tutuyor. Bağımsız oyun istisnası var ama
   koşullu. Bu müzik oyuna girmeden önce şartlar kontrol edilmeli (paket P02).
4. Depo büyüyor (`.git` 655 MB) ve Git LFS yok. Yüzlerce model gelmeden önce bunun kurulması gerek (P03).
5. Sizden istenen el işleri az ve tarihli; listesi §6'da. En önemlisi: ilk paketlenmiş oyunu çift tıklayıp açmak
   ve bir arkadaşa göndermek.

---

## 1. The bar: testable statements

"AAA" here means the finish of the best small-team atmospheric games (DIRECTION_V2.md, head), not their
scale. In this discipline, finish is what a stranger never notices: the game opens, runs smoothly, remembers
them, never hitches at a beautiful moment, never shows a Windows dialog or an engine message, and closes
cleanly. Reviewers of small atmospheric games forgive a short length. They do not forgive stutter, crashes,
lost saves or broken controllers. Each line below can be judged **pass** or **fail** by a reviewer.

### 1.1 Stability
- B1. 0 crashes in 30 consecutive unattended runs of the vertical slice's full replay on the owner's PC, and
  0 in 10 on the modest reference machine (see B9). One GPU hang in 15 runs, as on 2026-11-27, is a fail.
- B2. A 2-hour soak (the replay looped, then idle on the pause menu) ends with resident memory within 5 % of
  the value at minute 10, and with 0 `ensure`, 0 `Error` and 0 of our own `Warning` lines in the log.
- B3. Any crash in a packaged build writes a minidump plus our own `SunturnCrash.txt` (build id, chapter,
  hour, last 200 core log lines) to a folder the player can find in one sentence of Turkish. It never shows
  an engine dialog in English and never sends anything without the player's consent.
- B4. Pulling the controller cable, alt-tab, minimising, changing the monitor, sleep/resume and the Windows
  focus-assist toast each leave the game running and paused, with no lost input state.

### 1.2 Performance and frame pacing (a 2.5D side-on game has no excuse)
- B5. **Owner's PC** (RTX 3090, 16 threads): 2560×1440 output at a locked 60 fps, preset "Sinematik".
  The 99th-percentile frame time is ≤ 16.9 ms over the whole slice replay, with TSR or native rendering.
  At 1920×1080 with "Yüksek", it holds ≥ 120 fps on a 120/144 Hz display.
- B6. **Modest reference machine** (target: RTX 2060 6 GB or GTX 1660 Super class, 6-core CPU, 16 GB RAM, SATA
  SSD): 1920×1080 output at a locked 60 fps on the "Orta" preset with TSR at ≥ 67 % screen percentage.
  p99 ≤ 18 ms. The light, the hour colours and Lale's silhouette must read the same as on "Sinematik": the
  mechanic is light, so no preset may change which flame lights what.
- B7. **No hitch over 25 ms** (more than one dropped frame at 60) anywhere in the slice replay after the
  first boot, including the first time each flame is kindled, the first karaltı, the first seam and the
  first hour turn. Shader/PSO hitches count. This is the reviewer's "stutter" line.
- B8. **Frame pacing is even at any refresh rate.** The core steps at a fixed 1/120 s. At 60, 75, 120, 144
  and 165 Hz, with v-sync on and with VRR, Lale's screen-space x position plotted per displayed frame is
  monotonic during a run, with no repeated or doubled step. That requires the shell to interpolate between
  the last two simulation states. The meter is P10.
- B9. A packaged build is *measured* on a second, weaker Windows machine before every public milestone, not
  argued from the 3090. If no such machine exists, a capped profile counts as the stand-in: the 3090 limited
  by `r.ScreenPercentage`, `t.MaxFPS`, the GPU power limit and a "low VRAM" pool cvar. It is labelled as a
  stand-in in every report.
- B10. Input to photon: a jump press shows Lale leaving the ground within 3 displayed frames at 60 Hz with
  v-sync on (the feel lab's numbers mean nothing if the shell adds latency). Measured by P10's input-to-pose
  log, not by eye.

### 1.3 Loading and boot
- B11. Double-click to first composed frame (the title, not a black window or a splash in English) in
  ≤ 12 s on the modest machine from a cold start, and ≤ 6 s warm. No "compiling shaders" text is ever
  shown to the player. If a first-run warm-up is needed, it runs behind the title art with a quiet Turkish
  line and a progress mark.
- B12. Moving through the whole town (one connected Saatli) never shows a loading screen, a pop-in of a
  building inside the frame, or a hitch over 25 ms at a streaming boundary. The only fades are the ones
  the story chooses.
- B13. Peak GPU memory ≤ 5.5 GB at "Orta" and ≤ 10 GB at "Sinematik". Peak process memory ≤ 6 GB.
  Install size ≤ 8 GB for version 1.

### 1.4 Display
- B14. Settings menu (Turkish first): preset (Düşük/Orta/Yüksek/Sinematik), resolution, window mode
  (borderless/fullscreen/windowed), v-sync, frame cap (30/60/120/144/unlimited), render scale, brightness
  calibration screen, subtitles size, rumble strength and off, and language. Every change applies without a
  restart, and all of it persists.
- B15. Ultrawide 21:9 and 32:9: the camera widens horizontally (the land is the largest clock, so more land
  is a gift), the UI stays anchored to a 16:9 safe area, and no out-of-world edge, unfinished set dressing or
  culled layer is ever visible. 16:10 (and the 1280×800 handheld size) letterboxes cleanly. Tested by P11's
  aspect sheet.
- B16. HDR is either correct or absent. Version 1 ships SDR, mastered for the hushed palette, with an
  in-game brightness screen (a dark lantern mark that must be "barely visible"). HDR output enters only if
  P11's HDR pass is done on a real HDR monitor the owner owns. A washed-out HDR mode is a fail.
- B17. Text: the smallest glyph is ≥ 18 px at 1080p (the Steam Deck floor is 9 px at 800 p and 12 px is
  recommended; we keep the adult, small-type look but never below that). Turkish letters ğ, ı, İ and ş are
  correct in every font at every size.

### 1.5 Input
- B18. Xbox, DualSense and DualShock 4 pads and the keyboard work with no setup and are hot-swappable. The
  on-screen glyphs follow the last device used within one frame. Rumble works on the Xbox pad through the
  engine's force feedback; on a DualSense over USB it works at least as plain rumble.
- B19. Every action can be remapped on keyboard and pad. Holding is never the only way to do something an
  accessibility toggle could turn into a press. There is no "press any key" wall.
- B20. Steam Input or DS4Windows running in the background does not double inputs (tested once on the
  owner's PC with Steam open).

### 1.6 Save
- B21. Saves are written atomically (temp file, flush, rename, one backup kept) to
  `%LOCALAPPDATA%\Gundondu\Saved\` (never OneDrive Documents, never a path with Turkish letters required).
  Killing the process at any moment during a save, 200 times in a row, never leaves an unreadable save.
- B22. Every save carries its format version and the build id. A save from any earlier public build loads
  in the current one or is migrated, proven by a committed corpus of real saves and a test that loads each
  one (`st_save` is versioned as `"format": 1`; the corpus does not exist yet).
- B23. Autosave at every seam, household change and chapter mark. Quitting at any point loses less than
  2 minutes of play.

### 1.7 The shipped product
- B24. One command on the owner's PC produces a Shipping build (no console, no F-keys, no debug HUD, no
  "maquette" text), zipped as `Gundondu_<version>_<build>.zip`. Unzipped anywhere (including a path with
  Turkish letters or spaces), it runs by double-click on a clean Windows 10/11 with only the GPU driver
  installed. The engine's prerequisites installer is included and silent.
- B25. Version string `0.MINOR.PATCH+<git short hash>` on the title screen corner (small), in the log, in
  the crash file and in the save.
- B26. The packaged build passes a "stranger's PC" smoke test: a second Windows user account with no
  Unreal, no Visual Studio and no Python. Ideally it also passes on a friend's PC.
- B27. A `THIRD_PARTY.txt` (Turkish + English) ships in the build and lists every font, sound, model
  source, generator, library and the engine's notice. Every entry is backed by a dated copy of the licence
  or terms in `docs/legal/`.

### 1.8 Testing and the pipeline
- B28. Every push runs, on Linux: the core suite (6 configurations), lint, the mock compile and its
  self-test, the Python setup tests, the data validator, `st_sim --solve-all` and the asset validator.
  A red check blocks the hand-off to the PC helper.
- B29. In the engine: the slice replay (round-8 harness) runs nightly on the owner's PC in Shipping and
  Development. It produces the core's digest (must match Linux), a timing CSV, and N named screenshots
  compared against approved goldens by a perceptual metric with a per-shot threshold. A regression is
  shown as a side-by-side sheet, not as a number alone.
- B30. Every asset in the game has passed the kit's validator. It has a name in the registry, a source and
  licence record, a triangle and texture budget, a LOD or Nanite decision, and a turntable/contact-sheet
  render someone looked at. Unregistered assets cannot be imported (the setup refuses them).

### 1.9 Production
- B31. There is one milestone plan with dates in weeks, each milestone ending in something the owner can
  play, and a "cut list" decided in advance for when a milestone slips.
- B32. Nothing that the player sees is called "final" until it has been seen **in the real engine**, in a
  packaged build, at the modest preset.

---

## 2. The audit: what exists tonight

Evidence read or looked at: HANDOFF.md §2b–2d, DIRECTOR_NOTES.md §1–12, TECH_SPEC.md §9–10, the PC run report
rounds 1–8 (`docs/handoff/pc_runs/2026-11-27/REPORT.md`), `demo1/d1_t3.jpg`, `previews/kf1/KF1_B.jpg`,
`previews/ui/_contact_sheet.jpg`, the M3 report, `Sunturn/Config/*.ini`, `Sunturn.uproject`, `.gitignore`,
`.gitattributes`, `Sunturn.Build.cs`, `Core/st_game.cpp`, `Core/st_save.h`, `Shell/SunturnPlayerController.cpp`,
`docs/AUDIO.md`, `docs/COZYKIT.md`, the audio reports, `git count-objects`. I started `make -C native test` here
and it was still compiling when I wrote this (the 277/277 figure is the director's verification from the M3
report, not mine).

"In hand" means: being built tonight by a named brief. It is not a gap unless the brief is under-scoped.

| # | Item | State | Evidence | Note |
|---|---|---|---|---|
| A1 | Portable core: tests, sanitizers, 6 configs, MSVC clean | **fine** | M3 report: 277 tests × 6, soak, `--solve-all`; PC rounds 1, 5 and 8 compiled core with 0 warnings | The best-built part of the project. |
| A2 | Linux gate: mock compile, stubs from facts, setup tests | **fine, manual** | `native/mock_compile.sh`, 70 setup tests; HANDOFF §2b: "lags behind the PC after every helper round" | Not run automatically; no CI (A20). |
| A3 | Round 8 build broke three times on files not in git | **weak** | REPORT round 8: `C2660`, missing `st_world_hour.cpp`, `LNK2001 EndPlay` | No pre-push check that the tree is complete. Cheap fix in P01. |
| A4 | Real game mode driven by `st::Game`'s FrameView | **missing** | `grep st::Game Shell/` finds nothing; HANDOFF §3 "Not started: wiring the shell to the core"; task #9 lists it last | The game does not exist in the engine yet. Every engine gap below depends on it. |
| A5 | Fixed-step simulation without render interpolation | **missing (latent judder)** | `st_game.cpp:32` `fixed_step = 1/120`, the loop at 591–623 and `frame()` at 626 fill the frame from the last step only | At 144/165 Hz or VRR some displayed frames repeat a state, and Lale stutters while running. Invisible at a fixed 60/120. B8 fails by construction. P04. |
| A6 | Character component (core-posed skinned mesh + springs) | **in progress, under-scoped engine side** | REPORT round 7: `UPoseableMeshComponent`, 80 bones, 7–8 µs; `SunturnSkelTest` is an EXPERIMENT; FBX only; the setup runner does not import skins | No brief owns: the runner importing FBX skins, bounds and culling of a posed mesh, motion-vector correctness for TSR (ghosting on fast hair), shadow LOD of the coat, cost with 12 households on screen. P05. |
| A7 | Level streaming for one connected town | **missing, and constrained** | TECH_SPEC §9.1 forbids World Partition and Landscape; everything is spawned at runtime from JSON; probe has 116 placements | Hundreds of instanced meshes across a town need our own zone streaming (core decides, shell spawns over frames). There is no design and no test. P06. |
| A8 | Vista layers in the engine | **in progress (vista round), engine contract not owned** | DIRECTOR_NOTES §11 "the layer contract for the previz and the engine"; KF1_B shows painted hills and stars in Blender | No measured cost of far layers (cards vs geometry vs captured panoramas) under Lumen/VSM; parallax and ultrawide edges untested. Part of P06/P11. |
| A9 | Audio director in the shell | **weak** | `Shell/SunturnAudio.cpp` is 122 lines; no submix, no ducking, no loudness target in the engine; nobody has listened (HANDOFF §3) | The audio discipline sets the sound; the engine plumbing (buses, voice limits, streaming, device change) is mine. P07. |
| A10 | Input devices | **weak** | `SunturnPlayerController.cpp:328–374`: polling of keyboard + `Gamepad_*` keys; rumble via `PlayDynamicForceFeedback` (round 6) | Never pressed by a human (HANDOFF §3). No DualSense test, no remapping, no glyph switch, no Steam Input check, no hot-plug. P08. |
| A11 | Save files | **in progress (core fine), shell absent** | `st_save.h:4` versioned and tolerant; M4 report | No location, atomic write, backup, kill test, migration corpus or cloud-folder decision. P09. |
| A12 | Performance budgets and targets | **missing** | Only measured fps: 130–141 at 1080p on the 3090 for a probe (REPORT §15, R3.7); core bench 75 µs median | No GPU budget per pass, no modest machine, no p99, no hitch metric, no memory figure, no Lumen/VSM settings per preset. P10. |
| A13 | Shader / PSO hitches | **missing** | `DefaultEngine.ini` has no PSO settings; probe shots only check "no grey default" (REPORT §15) | Runtime-created dynamic material instances and late-loaded meshes are the classic UE5 first-use stutter. Epic: keep precaching on, add a bundled cache if hitches remain. P10. |
| A14 | Quality presets, ultrawide, HDR, v-sync, brightness | **missing** | F2 cycles scalability as a debug key (TECH_SPEC §9.3); UI contact sheet shows a pause menu with "Görüntü kalitesi" only | The settings screen is drawn by the core (good), but none of the B14 options are wired to the engine. P11. |
| A15 | Packaged Shipping build | **missing (never made)** | HANDOFF §3: "Never exercised on the PC: ... a packaged build"; `DefaultGame.ini` stages `Data/` as non-UFS and always-cooks `/Game/Sunturn/Gen` | Config is prepared and has never been proven. Risks: Python setup content not cooked, loose JSON paths, fonts, the shell's runtime `LoadObject` paths, `Oyna.bat` relying on the editor binary. P12. |
| A16 | Crash reporting, logs, versioning | **weak** | `-unattended` suppresses the dialog (REPORT R3); crash folder written under `Saved/Crashes`; F9 diagnostics exist; no version string anywhere | No build id, no player-facing crash file, no privacy decision on `bSendUnattendedBugReports`. P12. |
| A17 | GPU hang (1 in 15, software Lumen + VSM) | **open, unexplained** | REPORT §15 finding 1, R3.1: none since in ~40 runs | It may come back with real content density. The cheapest test is P10's 30-run loop with the GPU crash dump enabled. |
| A18 | Emissive does not bloom; statics have no emissive control | **open** | REPORT R3.7 (EmissiveStrength 10 reads as ~1–2), R5.3 (lamp burns all day) | The mechanic *is* light. Owned by VFX/art for the look; the engine bug hunt is mine in P05/P06 (dynamic instance per instanced group). |
| A19 | Screenshot comparison in the engine | **weak** | Unattended shots exist (`-SunturnShot*`); comparison is by an agent's eye; round 8 replay checks digests | No golden set, no metric, no sheet. P13. |
| A20 | Continuous checks | **missing** | No `.github/` folder; no hook; gates run by hand | P01. |
| A21 | Asset pipeline at scale | **in progress, under-scoped** | `pipeline/cozykit` has validate V1–V12, budgets (COZYKIT.md:87), an ingest path for Tripo; every import has **Nanite turned off** (REPORT §7); no LOD rule; Interchange makes 4 textures from 1 image (R5.2); 17 meshes imported so far | For 300–600 assets: no naming registry check in the setup, no LOD/Nanite policy, no texture memory budget per zone, no dedupe of Interchange textures, no import time at scale (each editor start loads every mesh once, R3.3). P14. |
| A22 | Generator licence terms (Tripo) | **missing** | `grep -i licen` finds nothing in `tripo__evaluation.md`, `STYLE_DECISION.md` or `DIRECTION_V2.md`; owner has an annual paid plan | Tripo's help pages say paid-plan outputs may be used commercially. The binding Terms were not saved, and outputs made through the MCP server under the owner's account must be confirmed as covered. P02. |
| A23 | **Music licence (ElevenLabs Music)** | **risk, unverified** | `docs/AUDIO.md:12` "music 11, ElevenLabs music"; Eleven Music model terms (Exhibit A, read tonight): all plans except Enterprise Music exclude "Studio Games"; separate "Indie Game" clause with a revenue test of < $500,000 and a 60-day rule | The music may be usable under the Indie Game clause, or it may not. Nobody has checked which plan made it. The music is also due to be re-judged for the new tone. P02 decides before any public build. |
| A24 | Sound effects and voice licences (ElevenLabs) | **unverified** | audio report: 29,606 credits used; the plan is not recorded | Paid plans carry a commercial licence for sound effects; free plans do not. The plan and date must be recorded. P02. |
| A25 | Fonts | **mostly fine** | `Content/Sunturn/Data/fonts/OFL_*.txt` for Cormorant Garamond, Patrick Hand, Nunito; `pipeline/ui/fonts/` has OFL for EB Garamond, Caveat, Cedarville Cursive | OFL allows embedding. Missing: one `THIRD_PARTY.txt` that ships, and a check that each shipped TTF has its licence beside it. P02. |
| A26 | Engine licence | **noted, not filed** | none in repo | Standard EULA: 5 % of lifetime gross over $1 M, and the $1 M exclusion requires a "Notice of Distribution". Epic Store sales are royalty-free. One page in `docs/legal/`; nothing to pay now. P02. |
| A27 | Store AI disclosure | **missing** | none | Steam's form asks for pre-generated AI content that ships to players (models, sound, music): yes, for this game. Write the honest text early. P02. |
| A28 | Source control with large binaries | **weak** | `.git` 655 MB, 1,688 tracked files, 128 GLB, 11 FBX, 192 WAV, ~400 images, **no LFS** (`.gitattributes` has only `*.bat eol=crlf`); `pipeline/_explore/lale_round1` alone holds 8 MB GLBs ×14; `SourceAssets/audio` 118 MB with 63 MB of stereo WAV bells | GitHub warns at 50 MB per file and hard-blocks at 100 MB, and clones over GitHub Desktop slow down. Engine binaries are not committed (Gen/ is ignored), which is right. P03. |
| A29 | Schedule | **missing** | DIRECTOR_NOTES §2 has an order, not dates; HANDOFF §4 is "partly overtaken" | No milestone has a date, an exit test or a cut list. §5 below. |
| A30 | The light maquette (the only thing that plays) | **fine as a test rig** | `d1_t3.jpg`: legible, labelled "oyunun görüntüsü değildir", Esc quits, replay OK on round 8 | It is honestly labelled. It must never be packaged for anyone but the owner. |
| A31 | Project hygiene on the PC | **fine** | AndroidFileServer disabled, ini churn handled, `Derle.bat` finds the engine on D: | Good work. Keep the habit for every plugin the editor enables by default. |
| A32 | Things in hand tonight (not gaps) | in hand | KF1 (`kf1_look_frame.md`, `kf1_pc_round.md`), Lale round 1 and boards (`character_studio.md`, `lale_round1_pc.md`), motion test (`lale_motion_rnd.md`), feel lab 0+A (`feel_lab.md`), core integration and reviews (`core2/*`), vista round, Saatli design, PC render farm (`pc_render_farm.md`) | Under-scoping in these is listed above at A6, A8 and A21. |

---

## 3. Work packages (ordered)

Order rule: unblock what everything waits for (the wired game, CI, legal), then what reviewers punish
(hitches, pacing, crashes), then scale. "Cost" counts agent-hours plus PC time (1 = one agent, one hour).
"PC" means the PC helper session; the owner is named only where hands are needed.

### P01 — Every push is checked (Linux CI and a pre-hand-off gate) · impact 7 · cost 2
**Needs:** nothing. **Owner never says:** "it built for you but not on my PC."
- Write `tools/ci/gate.sh`. One command runs: `make -C native test` (or `test-all` with the known lint skip),
  `bash native/mock_compile.sh` and `--selftest`, `pipeline/tests/test_setup.py`, `pipeline/validate_data.py`,
  `native/build/st_sim --solve-all --check-data --check-clips`, and the cozykit validator over every registered
  asset. It prints one summary table and exits non-zero on any failure.
- Add a **tree-completeness check**: every file referenced by `#include` in `Source/` and every `.cpp` the
  Makefile builds is tracked by git (`git ls-files --error-unmatch`). This would have caught all three round-8
  failures.
- Add `.github/workflows/gate.yml` running the same script on `ubuntu-24.04` with the apt line from HANDOFF §5
  (no bpy steps in CI unless cached; Blender renders stay local). Agents do not commit it: the director does.
- Record wall time per step; the whole gate must finish in ≤ 15 min on 4 cores, or be split into "fast"
  (every push) and "full" (nightly).
- **Done:** one red check is shown to fail the script and the workflow (a deliberately broken test on a scratch
  branch, reverted). The summary table is pasted into `docs/handoff/reports/ci__gate.md`.

### P02 — Licence file and legal ledger · impact 9 · cost 2
**Needs:** nothing (the owner confirms two plan names). **Owner never says:** "can I actually sell this?"
- Create `docs/legal/` with one dated Markdown per source, holding the relevant clauses quoted with the URL and
  retrieval date. Cover: Unreal EULA (royalty, Notice of Distribution); Tripo Terms of Service (paid-plan
  ownership, outputs made through the MCP/Studio route, training opt-out); ElevenLabs general terms, sound
  effects and voice; **Eleven Music model terms** (Studio Game exclusion, Indie Game clause, 60-day rule); the
  OFL for each font; any Python or JS library whose code ships (none should).
- Build `docs/legal/LEDGER.csv` with one row per shipped file family: id pattern, source (synth / ElevenLabs
  SFX / ElevenLabs Music / Tripo / hand-made in Blender / OFL font), plan in force at generation date,
  licence, attribution needed y/n.
- Write a verdict for the 11 music pieces: (a) usable under the Indie Game clause, with the conditions written
  out, or (b) not usable, in which case they are replaced (by the audio team's re-judging, synthesis, or a
  composer). The default until the verdict is **(b) for any public build**.
- Write the Steam "pre-generated AI content" disclosure text (TR + EN), honest and specific: 3D bases
  generated and then remodelled, sound effects generated, music [per verdict].
- Generate `THIRD_PARTY.txt` from the ledger with `tools/legal/third_party.py`; it is staged with the build (P12).
- **Done:** every file under `SourceAssets/` and `Content/Sunturn/Data/fonts/` matches exactly one ledger row
  (checked by a script added to P01's gate); the music verdict is signed by the director; the owner's two
  answers (which ElevenLabs plan and since when; Tripo plan) are recorded.

### P03 — Large files: LFS, budgets, and moving exploration out · impact 6 · cost 2 (+ owner 10 min)
**Needs:** the director's go (it changes history policy, not history). **Owner never says:** "GitHub Desktop
says the repository is too big."
- Write `docs/SOURCE_CONTROL.md`: which file types are LFS (`*.glb *.fbx *.wav *.ogg *.png *.jpg *.exr
  *.blend *.ttf` under `Sunturn/SourceAssets/`, `previews/`, `pipeline/_explore/`), what is never committed
  (Gen/, DerivedDataCache, `.render-venv`, crash dumps, local engine sample content), and a per-file ceiling
  (8 MB without a director's note).
- Draft the `.gitattributes` LFS lines and the `.gitignore` additions for the director to commit. Do **not**
  rewrite history: old blobs stay, and new ones go to LFS from a dated commit.
- Check the GitHub LFS storage and bandwidth quota of the owner's account (`gh api`) and estimate a year of
  growth: about 600 assets at ~3 MB, plus previews.
- Write a pruning rule for `pipeline/_explore/`: exploration that has been decided is summarised in a report
  and its binaries move to a release asset or an LFS-only archive branch.
- Bells: re-render `SourceAssets/audio/tuned/` long tails as mono OGG (HANDOFF §3 already asks; 63 MB → ~8 MB).
- **Done:** a fresh clone with GitHub Desktop on the PC (helper measures) is faster than before; `git lfs ls-files`
  lists the new types; KURULUM.md has one Turkish paragraph on "Git LFS kurulu olmalı" if it is not bundled
  with GitHub Desktop (it is; verify).

### P04 — Smooth at any refresh rate: render interpolation · impact 8 · cost 3
**Needs:** the core integration (task #9) landed. **Owner never says:** "it stutters on my 144 Hz monitor."
- In the core: keep the previous and current `FrameView` transforms (player, people, props, camera, springs
  output) and expose `Game::frame(float alpha)` where `alpha = acc / fixed_step`. Interpolate positions
  linearly, rotations by nlerp, and the hour and colours linearly. Never interpolate discrete events (a
  flame changing its hour, UI state). Write native tests: alpha 0 and 1 reproduce the two steps exactly, and
  determinism of the digest is untouched (interpolation is output-only).
- Camera: interpolate the camera from the same alpha, so that a moving camera and Lale never disagree (the
  classic "jittering hero" bug).
- Shell: call `frame(alpha)` once per engine tick. Default frame cap from settings; `t.MaxFPS` and v-sync
  through the engine settings API (verify in UE_API_FACTS before use).
- Write a native tool `st_sim --pacing <hz>` that simulates display ticks at 60/75/120/144/165 Hz with ±10 %
  jitter and writes Lale's per-frame screen x to CSV plus a PNG plot (a "pacing strip"). It flags any
  non-monotonic or zero-delta frame during a run.
- **Done:** the pacing strips at five rates are flat-stepped with no zeros, before (fails) and after (passes)
  pictures are in the report, and the PC helper's capture at 144 Hz windowed (if the owner's monitor allows)
  shows the same.

### P05 — The real character component · impact 9 · cost 5 (+ PC rounds)
**Needs:** round-7 result (done), Lale's rig with spring bones from the character team. **Owner never says:**
"her hair smears", "she disappears at the screen edge", "the game slows down when the town is full."
- Turn `SunturnSkelTest` into `USunturnFigureComponent`: a poseable mesh per person/animal, its pose written
  from the FrameView's joint list (80 + n bones, by name map built once), and its bounds set from the core's
  pose (not the reference pose), so it never culls while visible and shadows never pop.
- Extend the Python setup runner to import skinned **FBX** through Interchange (as round 7 did by hand) into
  `Gen/Characters/<id>/`, write skeleton, bone list and bounds into `gen_manifest.json`, and refuse skinned GLB
  with a clear message. Update the fake `unreal` module and tests.
- Motion vectors: verify TSR gets correct velocities for code-posed bones (previous-frame bone transforms).
  Test with a fast swinging braid; capture and look for ghosting. If it ghosts, record the cvar or component
  flag that fixes it, verified against 5.8 source by the helper.
- Cost: a test scene with 24 posed figures (twelve households, both halves) at 1080p. Record game-thread µs,
  GPU skinning ms and shadow ms. Decide on a shadow LOD and a far-figure fallback (fewer bones updated past
  25 m).
- Emissive per instance: give instanced statics with `emit_*` slots one dynamic instance per group, so lamps
  obey the hour (REPORT R5.3). Chase the R3.7 bloom mismatch (which scalar Interchange's parent multiplies).
- **Done:** a PC round with three captures: Lale running across the screen edge (no culling), the braid
  close-up (no ghosting), and 24 figures (budget table). Bloom on `emit_test` ≥ the authored strength, with
  numbers.

### P06 — One connected town: zone streaming and vista layers in the engine · impact 8 · cost 6
**Needs:** the Saatli design's zone list (in hand), P05's component. **Owner never says:** "a house popped in",
"it froze when I walked down the lane."
- Design note `docs/design/STREAMING.md`: the town is cut into zones by the core (data), each with its
  instanced-mesh groups, lights, figures and vista layers. The core publishes "zones wanted" (current ±1 by
  camera direction and speed); the shell loads asynchronously (`StreamableManager` or `LoadPackageAsync`,
  verified in facts) and spawns instances over several frames with a per-frame budget (≤ 2 ms game thread).
  No World Partition, as the spec says, and no level assets.
- Core: zone graph and prefetch distances, with native tests (a player sprinting at max speed is always ≥ 1.5 s
  ahead of the next unloaded zone).
- Shell: a spawn queue with a ms budget; unload with hysteresis; a stat line in F1 (zones loaded, instances,
  pending ms).
- Vista layers: measure three implementations of a far layer under Lumen + VSM on the 3090 and the stand-in
  profile: (a) real geometry with Nanite, (b) baked cards with emissive-free unlit material plus fog, (c) one
  captured panorama per hour band. Pick per layer distance and write the contract with the vista team.
- Lumen scene: decide whether far layers are excluded from Lumen and distance fields (they usually should be).
- **Done:** `st_sim` sprint test across all zones with no gap; a PC round replays a full lane walk with the
  hitch logger from P10 showing 0 frames over 25 ms at zone boundaries; a stats table for the three vista
  options.

### P07 — The audio director (engine plumbing) · impact 7 · cost 4
**Needs:** core's AudioCmd stream (exists), the audio team's mix targets. **Owner never says:** "the music is
louder than the voices", "sound cut out when I plugged in headphones."
- Replace the probe's 122-line `SunturnAudio` with an audio director: submixes for music, ambience, effects,
  UI and voice; per-bus volume from settings; ducking of music under the notebook's voice lines (side-chain by
  envelope in code if no asset-free API exists); voice limit and priority; distance and pan on the play plane
  (x → pan, z → low-pass), not 3D HRTF.
- Streaming: music and long ambiences stream, and short one-shots are loaded per zone (memory budget in B13).
- Loudness: an integrated-loudness meter in Development builds (a running −23/−16 LUFS display in F1, computed
  from the master submix if an envelope API is verified; otherwise offline from a recorded WAV).
- Device change: hot-swap output device without silence; mute on focus loss as a setting.
- A **blind listening tool** for agents: `tools/audio/mix_report.py` renders a 60-second slice of the replay's
  audio from the core's AudioCmd log offline (using the same WAV/OGG files and bus gains) to a WAV plus a
  stacked loudness/spectrogram sheet per bus, so agents can judge masking and levels without ears.
- **Done:** the PC helper records a 2-minute packaged-build capture; the meter reads within ±1 LU of the
  offline render; the sheet shows music ducked ≥ 6 dB under every voice line.

### P08 — Input: every pad, every key, glyphs, remapping · impact 7 · cost 3 (+ owner 15 min)
**Needs:** P04 shell wiring. **Owner never says:** "my PlayStation controller doesn't work."
- Device detection: last-used device per frame (any key, any gamepad axis over deadzone), exposed to the core
  so the UI draws the right glyph set (Xbox, PlayStation, keyboard). The glyph art is drawn by our UI team,
  original and not copied.
- Remapping: bindings live in the core's settings (save file), not ini. The shell maps `FKey` names to core
  actions through one table. A conflict check is included.
- DualSense / DS4 over USB and Bluetooth: verify which `EKeys::Gamepad_*` arrive through the engine's default
  XInput/RawInput path on 5.8 without plugins. If they do not, document the cheapest supported route (Steam
  Input's XInput emulation when launched through Steam) and say so in KURULUM. Do not add a third-party plugin.
- Rumble: route the core's feedback channel to `PlayDynamicForceFeedback` with a global strength setting and an
  off switch. Rumble pauses with the game.
- Test card for the owner (Turkish, one page): plug in each pad you own, press the listed buttons, read the
  on-screen echo. The helper reads the log.
- **Done:** the owner's test card is filled for every pad they own; an input-echo log shows every action from
  every device; remap survives restart.

### P09 — Saves that never die · impact 8 · cost 2
**Needs:** M4 save (done). **Owner never says:** "I lost my progress."
- Shell: save path `FPlatformProcess::UserSettingsDir()` or `FPaths::ProjectSavedDir()` in Shipping (verify
  which one resolves to `%LOCALAPPDATA%\<project>\Saved` when packaged). The core writes the bytes; the shell
  does temp-write, flush, rename, and keeps one `.bak`; on a load failure it falls back to `.bak` and tells the
  player in one quiet line.
- Native: a kill-mid-write fuzz (truncate the temp at every byte offset of a real save; the loader must choose
  `.bak` or the newest valid file, never crash).
- Corpus: `native/tests/fixtures/saves/` gets a real save from every public build from now on; a test loads
  each one. The save carries build id and format.
- Settings (graphics, input, audio) live in a separate file from progress, so a bad settings file never costs
  progress.
- **Done:** fuzz test in the gate; a PC round kills the packaged game during autosave 50 times
  (`taskkill /F` from a script) with 50 successful reloads.

### P10 — Performance: budgets, hitch hunter, the modest machine · impact 9 · cost 5 (+ PC nightly)
**Needs:** P04 wiring, a dressed scene (KF1 engine frame). **Owner never says:** "it stutters", "my friend's
PC can't run it."
- `docs/PERF_BUDGET.md`: frame budgets per preset (e.g. "Orta" on the modest card at 1080p: GPU 14 ms =
  base pass 3, shadows (VSM) 3, Lumen GI + reflections 4, fog/volumetrics 1.5, post + TSR 1.5, UI 0.5,
  headroom 0.5; game thread 6 ms with core ≤ 0.5); memory budgets (B13); per-zone triangle and texture
  counts tied to P14.
- Presets: four `[ScalabilityGroups]`-based presets plus our cvars (Lumen quality, VSM resolution, volumetric
  fog grid, TSR screen percentage, shadow distance). "Düşük" turns Lumen off for a fallback sky light plus
  distance-field AO, and keeps every flame's light. Each preset is listed in a table with every cvar.
- Hitch hunter: a Development and Test build switch `-SunturnPerfLog` writes per-frame CPU game / render / GPU
  ms (`FPlatformTime`, `RHIGetGPUFrameCycles` if verified, or `stat unit` values) to CSV; any frame over 25 ms
  dumps the last 2 s of log plus a tag (what the core did that frame: first kindle, zone load, new material).
  The replay drives it.
- A **frame-time strip** for agents: `tools/perf/strip.py` turns the CSV into a picture (frame time over replay
  time, with event marks and the 16.7/25 ms lines; p50/p95/p99 per section), so an agent can judge pacing
  without watching.
- PSO: enable PSO precaching (default in 5.8; verify), log PSO misses (`r.PSOPrecache.Validation`), and if
  misses remain, record a bundled PSO cache from three replay runs per preset and ship it. A first-boot
  warm-up runs behind the title (B11).
- Modest machine: ask the owner (one line, §6) whether a friend or family PC with a mid card exists. If not,
  run the stand-in profile (B9).
- GPU hang watch: 30 consecutive replay runs nightly with Aftermath dumps kept locally and summarised.
- **Done:** budget doc signed; four presets; the strip of the slice replay at "Orta" on the stand-in profile
  shows p99 ≤ 18 ms and 0 frames > 25 ms after warm-up; 30/30 runs without a hang.

### P11 — Display: settings, aspect, brightness, HDR decision · impact 6 · cost 3
**Needs:** P10's presets, UI team's settings screen (drawn by the core). **Owner never says:** "it looks wrong
on my ultrawide", "it's too dark on my TV."
- Wire every B14 option from the core's settings to the engine (`UGameUserSettings` resolution, window mode,
  v-sync, frame limit; `r.ScreenPercentage`; gamma via post-process exposure bias, not the OS). Apply without
  restart. Persist in the settings file (P09).
- Aspect: the camera keeps vertical FOV and widens horizontally for wider screens up to 32:9. The core reports
  the dressed width of each zone; if a 32:9 view would show undressed space, the camera pulls in or vignettes
  to the dressed edge. The UI anchors to a centred 16:9 safe rect.
- **Aspect sheet** tool: the replay captures six named shots at 16:9, 16:10, 21:9, 32:9 and 1280×800 and
  tiles them into one contact sheet with the safe rect drawn, so agents can look for bare edges.
- Brightness screen: a dark lantern mark on near-black that should be just visible; it sets exposure bias.
- HDR: a written decision (default "SDR only for v1") and, if the owner has an HDR monitor, one test of the
  engine's HDR output with our grade, judged against SDR side by side. No HDR toggle ships untested.
- **Done:** the aspect sheet with no bare edge; every option survives a restart; the HDR decision is in
  `docs/PERF_BUDGET.md`.

### P12 — The double-click build: Shipping, zip, crash file, version · impact 10 · cost 4 (+ owner 10 min)
**Needs:** P04 (a real game mode); can start on the maquette as a dry run **tonight**. **Owner never says:**
"how do I send this to a friend?"
- `Sunturn/Paketle.bat` (ASCII, CRLF, like `Derle.bat`): finds the engine; runs `RunUAT BuildCookRun -project=…
  -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -archive -archivedirectory=…
  -prereqs -nodebuginfo` (verify each flag in 5.8 docs); writes a log; zips to `Builds/Gundondu_<ver>_<hash>.zip`;
  prints BAŞARILI/HATA in Turkish with the failure lines.
- Version: `tools/version.py` writes `Content/Sunturn/Data/version.json` (semver + short hash + date) before
  the cook; the core shows it on the title, in the log, in the crash file and in saves.
- Shipping behaviour: no F-keys, no debug HUD, no maquette help text; `-SunturnSafe` still honoured; logs to
  `%LOCALAPPDATA%` in Shipping (`bUseLoggingInShipping` decision recorded; if it requires a source engine
  build, use our own file logger through the core's `st_log`).
- Crash: on start, if a previous run did not end cleanly (a marker file), show one quiet Turkish line where
  the crash file is, with the option to open the folder. No automatic upload. Decide
  `bSendUnattendedBugReports=False` explicitly in config.
- Cook check: every path the shell loads by string is in `DirectoriesToAlwaysCook` or referenced; a script
  compares `gen_manifest.json` paths against the cooked package list.
- Smoke test on the PC under a second Windows user, unzipped to `C:\Users\<user>\Masaüstü\Oyun Deneme\`
  (spaces and Turkish letters on purpose).
- **Done:** the maquette (dry run) and then the slice each produce a zip that starts under the second user;
  the helper's report lists size, cold boot time and the log path; the owner double-clicks it once.

### P13 — Regression in the engine: replay, goldens, sheets · impact 7 · cost 3 (+ PC nightly)
**Needs:** round-8 replay harness (done), P12's packaged path. **Owner never says:** "this was fine yesterday."
- Nightly on the PC (when the owner leaves it on; a Windows scheduled task the owner approves once): pull,
  build Development and Shipping, run the replay in both, compare the core digest to Linux, capture N named
  shots per chapter at fixed hours, run P10's perf log.
- Golden images: `Content/Sunturn/Data/goldens/<shot>.png` approved by the director. The metric is a
  perceptual difference (SSIM on luminance plus a mean ΔE on the light pools), with a per-shot threshold, since
  Lumen is noisy frame to frame (capture after 5 s settle, at a fixed seed). Output:
  `report/<date>/sheet.jpg` with golden | new | difference heat map per shot.
- Linux side: the same shots from the Blender previz are a separate set; never mixed.
- Push results to the session branch under `docs/handoff/pc_runs/nightly/<date>/` (small JPEGs only).
- **Done:** one intentional regression (a lamp moved 1 m) is caught by the sheet and one unchanged run passes
  all shots; the digest match is printed in the summary.

### P14 — The asset pipeline at 600 assets · impact 8 · cost 5
**Needs:** cozykit (done as infrastructure), Tripo ingest. **Owner never says:** "the editor takes ten minutes
to open", "the textures are blurry", "the game is 40 GB."
- Registry gate: the setup imports only ids present in the kit's registry with a passing validation record
  (hash-matched); everything else is reported and skipped.
- LOD/Nanite policy (written, then enforced by the validator): Nanite on for opaque static buildings, walls,
  rocks and landforms over 20k triangles (it is off on every import today); classic LODs (auto, 3 levels) for
  masked foliage and anything that animates; far-silhouette assets never Nanite. Verify Nanite with masked
  materials and Lumen in 5.8 before relying on it.
- Texture budget per zone (from P10): e.g. ≤ 600 MB streamed pool at "Orta"; the kit reports each asset's
  texture memory after BC compression; a zone sheet sums them. 2048² only for hero assets near the play
  plane; 1024² default; far layers 512².
- Dedupe: fix the Interchange one-texture-per-use duplication (R5.2) in the setup by re-pointing instances at
  one texture asset, or import textures once and build our own material instances.
- Import at scale: time an import of 200 synthetic assets on the PC; make the per-start discovery incremental
  (R3.3 notes every mesh is loaded once per start).
- Naming: `<set>_<thing>_<variant>` enforced by the validator; collisions refused.
- A **contact sheet per zone**: every asset in the zone rendered at game-camera scale on one page, with
  triangle and texture-memory labels, so the art director sees outliers at once.
- **Done:** 200-asset synthetic import measured (time, disk, memory); validator rejects an unregistered and an
  over-budget asset; the zone sheet exists for the KF1 street.

### P15 — The production plan and the risk register · impact 8 · cost 1
**Needs:** this file, the other nine audits. **Owner never says:** "when can I play it?"
- `docs/PLAN.md` (Turkish summary first): milestones of §5 with week numbers, exit tests (the B-lines that must
  pass), cut lists, and the owner's hands per milestone (§6).
- `docs/RISKS.md`: the register of §4 with an owner, a cheapest test and a date; reviewed at every milestone.
- **Done:** the director signs both; the owner gets a half page in Turkish.

---

## 4. Risks and their cheapest tests

| Risk | Likelihood | Damage | Cheapest test | Package |
|---|---|---|---|---|
| Packaging fails late (string-loaded assets not cooked, Python-made content missing, loose data path) | high | high | Package the **maquette** tonight and run it under a second user | P12 |
| PSO/shader hitches on first kindle of each hour colour | high | high | Replay with `-SunturnPerfLog` in a packaged build after deleting the driver shader cache | P10 |
| Judder at high refresh | certain (by code) | medium | `st_sim --pacing 144` | P04 |
| Music not licensed for a sold game | medium | very high | Read Exhibit A and the Indie clause against the plan used; 1 hour | P02 |
| Modest PCs cannot hold 60 with Lumen + VSM + volumetric fog | medium | high | Stand-in profile run of the KF1 engine frame | P10 |
| GPU hang returns with dense content | low–medium | high | 30-run loop nightly | P10 |
| Code-posed figures ghost under TSR | medium | medium | Braid swing capture | P05 |
| Streaming hitches in one connected town | medium | high | Sprint replay with hitch log | P06 |
| Repo too large for the owner's clone or quota | medium | medium | `gh api` LFS quota check + clone timing | P03 |
| DualSense does not work without Steam | medium | medium | Owner plugs it in, 5 min | P08 |
| A save corrupts on crash | low | very high | Truncation fuzz | P09 |
| Owner's PC is the only test machine | certain | high | Ask for a second PC; else stand-in profile | P10 |
| The helper session's context fills and it loses the thread | high | medium | Keep every brief as a file; one brief per round | §6 |

---

## 5. The schedule: from tonight to version 1 (honest, in weeks of agent work)

Assumption: agents run most nights; the PC helper does one or two rounds a day; the owner gives about 30 minutes
a day. Weeks are calendar weeks from 2026-11-30. Each milestone's exit test is a set of B-lines.

| Milestone | Weeks | Contents | Exit test |
|---|---|---|---|
| **M0 — Proof of shipping** | 1 | P01, P02, P03, P12 dry run on the maquette; the version string | B24–B27 on the maquette zip; music verdict written |
| **M1 — The wired game** | 2–3 | core integration (in hand), shell driven by `st::Game`, P04, P05 first pass, P09, P08 basics | Lale runs and kindles in the engine from the real core; pacing strips pass; saves survive the kill test |
| **M2 — First dressed scene (KF1 street, playable)** | 4–6 | the street at 05:17 to dusk in the new look; feel lab phases B–C; P07; P10 budgets and presets | **Owner plays it** (vertical-slice-lite); 0 hitches > 25 ms after warm-up on the 3090; p99 measured on the stand-in |
| **M3 — Vertical slice** | 7–11 | one morning + one evening + one seam in Saatli, two households, the notebook, P06 streaming across 3 zones, P11, P13 nightly | B1–B13 on the owner's PC; B6 on the stand-in or a real modest PC; a friend plays the zip without help |
| **M4 — Stranger demo** | 12–16 | 30–45 minutes, polished; settings complete; crash file; store-page capture build; legal file final | 5 strangers play from a zip; 0 crashes; record where each stopped; Steam Next Fest-quality build |
| **M5 — Content complete** | 17–30 | the twelve households, the last lantern; P14 at scale | all content in, all assets validated, all goldens approved |
| **M6 — Version 1** | 31–36 | bug, polish and performance only; no new features after week 30 | every B-line passes; certification-style checklist signed |

Cut list, decided now: if M3 slips more than two weeks, cut households from twelve to eight before cutting
polish; if M4 slips, cut HDR, ultrawide beyond 21:9 and remapping on the pad (keyboard remapping stays).
Never cut: the replay regression, the save safety, the packaged smoke test.

---

## 6. What the owner must do with their own hands, and when

| When | What (Turkish card in KURULUM or a one-pager) | Time |
|---|---|---|
| This week | Tell the director which ElevenLabs plan made the audio and since when, and that the Tripo plan is the paid annual one (P02) | 2 min |
| This week | Say whether a second, weaker Windows PC exists (a friend's or family's) (P10) | 1 min |
| M0 | Double-click the first maquette zip unpacked on the Desktop; say whether it opened (P12) | 5 min |
| M0 | Allow the nightly scheduled task on the PC once, or say no (P13) | 5 min |
| M1 | Plug in every controller owned; follow the test card (P08) | 15 min |
| M1 | Start the helper session in Auto mode again when its context is full (HANDOFF §2b) | 5 min |
| M2 | Play the dressed street for 10 minutes; answer the feel lab's three questions | 15 min |
| M3 | Send the slice zip to one friend; forward their sentence | 10 min |
| M4 | Approve the Steam page AI-disclosure text and the THIRD_PARTY file (they are the owner's legal statements) | 10 min |
| Before any sale | Submit Epic's Notice of Distribution; register the store account | 30 min |

---

## 7. What to refuse

- **World Partition, Landscape, Niagara, UMG, Blueprints, MetaHuman, Chaos cloth.** The spec's thin shell is
  this project's strongest asset; every one of these is a second source of truth that no Linux agent can
  test. Our streaming, cloth (springs), UI (core draw list) and effects are already ours.
- **Hardware ray tracing and path-traced "photo modes"** for version 1. Software Lumen is pinned for a reason
  (one hang already), and the look is a hushed palette, not mirror reflections.
- **Consoles, Mac, Linux native and mobile ports before version 1 on Windows.** Proton/Steam Deck "Playable"
  is checked once at M4, not designed for.
- **Online anything**: accounts, cloud saves of our own, telemetry, achievements servers, automatic crash
  upload. If the store offers cloud saves, point it at the save folder; nothing more.
- **A custom engine build.** The launcher build of 5.8.x is the platform; a source build would break the
  owner's one-click workflow. If a feature needs a source build, it is cut.
- **Upgrading the engine mid-production.** 5.8.4 is frozen until version 1 unless a crash fix requires a
  hotfix point release, which is tested by the nightly before adoption.
- **Benchmarks on the 3090 alone presented as "it runs well".**
- **Committing the engine vendor's sample content** or anything retargeted from it (DIRECTOR_NOTES §8).
- **Automatic quality detection that changes what light does.** Presets may change resolution and fidelity,
  never which flame lights what.
- **Feature work after week 30.** Polish, performance and bugs only.
- **Steam "Early Access" as a way to ship unfinished.** The owner asked for a short, finished game.

---

## 8. Tools that let agents judge this discipline without eyes on motion or ears on sound

| Tool | What it makes visible | Package |
|---|---|---|
| `tools/ci/gate.sh` summary table | every check, red or green, with timings | P01 |
| Pacing strip (`st_sim --pacing <hz>`) | judder as a plot of per-frame position | P04 |
| Frame-time strip (`tools/perf/strip.py`) | hitches and p99 per section of the replay, with event tags | P10 |
| Aspect sheet | bare edges and UI overlap at five aspect ratios | P11 |
| Golden sheet (golden / new / heat map) | visual regressions overnight | P13 |
| Mix report (WAV + loudness / spectrogram per bus) | masking, ducking and levels without listening | P07 |
| Zone contact sheet with tris / texture MB labels | budget outliers in assets | P14 |
| Ledger check in the gate | any shipped file without a licence row | P02 |
| Build card (zip size, cold boot s, warm boot s, log path) | whether the product is shippable today | P12 |

---

## 9. Sources

- Epic Games, "Game engines and shader stuttering: Unreal Engine's solution to the problem" (tech blog):
  https://www.unrealengine.com/en-US/tech-blog/game-engines-and-shader-stuttering-unreal-engines-solution-to-the-problem
- Epic Games, PSO precaching for Unreal Engine:
  https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine
- Epic Games, Manually creating bundled PSO caches:
  https://dev.epicgames.com/documentation/en-us/unreal-engine/manually-creating-bundled-pso-caches-in-unreal-engine
- Epic Games, Avoiding runtime shader compilation:
  https://dev.epicgames.com/documentation/unreal-engine/avoiding-runtime-shader-compilation-in-unreal-engine
- Epic Games, Unreal Engine EULA change log (Notice of Distribution, $1 M exclusion):
  https://www.unrealengine.com/en-US/eula-change-log/unreal and FAQ https://www.unrealengine.com/en-US/faq
- ElevenLabs, Eleven Music model-specific terms (Studio Game exclusion, Indie Game clause), read 2026-11-27:
  https://elevenlabs.io/eleven-music-model-specific-terms
- ElevenLabs Help, "Can I publish the content I generate on the platform?":
  https://help.elevenlabs.io/hc/en-us/articles/13313564601361
- Tripo3D Help, "Can I use the model for commercial purposes?":
  https://www.tripo3d.ai/help/privacy-policy/can-i-use-models-commercially and
  "How to use Tripo models commercially": https://www.tripo3d.ai/help/privacy-policy/how-to-use-tripo-models-commercially
- Valve, Steamworks, Steam Deck compatibility review (text legibility 9 px minimum / 12 px recommended at
  1280×800, default controller configuration): https://partner.steamgames.com/doc/steamdeck/compat
- PC Gamer, Steam updates its AI disclosure form (content consumed by players):
  https://www.pcgamer.com/software/ai/steam-updates-ai-disclosure-form-to-specify-that-its-focused-on-ai-generated-content-that-is-consumed-by-players-not-efficiency-tools-used-behind-the-scenes/

**What I could not check:** anything in the real engine (I read the PC reports and looked at their pictures);
whether the current UE 5.8 defaults enable PSO precaching for this project's runtime-created materials; the
exact flags of `BuildCookRun` in 5.8; whether DualSense input reaches `EKeys::Gamepad_*` without Steam; which
ElevenLabs plan generated the audio, and whether the game would qualify under the Indie Game clause; the full,
binding Tripo Terms of Service (only Tripo's help pages); the owner's GitHub LFS quota; the result of
`make -C native test` started tonight, which was still compiling when this file was written.
