# Shell probe status (after the first real build)

Written 2026-11-27, after the first real Unreal Engine build on the owner's PC and the maintenance
pass that followed it. It replaces the round-1 release-gate text, which was written before any
real engine had seen the code. Evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md` (sections
1-16) and the files next to it. Tree state: HEAD `1770c20` (plus the working tree at review time).
To see everything that changed in this maintenance pass: `git diff 5be17e8 --stat`.

## Özet (Türkçe)

- **Derleme gerçek motorda çalıştı.** Unreal Engine 5.8.4 ve MSVC 14.44 ile ilk denemede
  derlendi: 0 hata, 1 uyarı (eski yazı tipi kurucusu). Uyarı düzeltildi; ikinci derleme 0 hata,
  0 uyarı. Core dosyalarının hiçbiri değişmedi.
- **Otomatik içe aktarma gerçek editörde çalıştı:** `Sunturn setup finished: 3 meshes, 239 sounds,
  0 errors`, 46 saniyede. OGG sesler de alındı.
- **İlk gerçek resimler geldi** (`-game` kipinde otomatik çekim, dört saat: gündüz, gece, şafak,
  alacakaranlık). Tahta, eksenler ve yakın küpler beklenen yerde ve boyutta. Ama:
  - üç TTF yazı tipi **hiç çizilmiyor**; her yerde motorun kendi yazı tipi var (Türkçe harfler
    doğru);
  - eksen oklarının ve küplerin malzemesi yok (gri, dokusuz);
  - büyük koyu sahne blokları uzak küpleri saklıyor;
  - bir kez ekran kartı çöktü (6 denemeden 1'i).
- **Hâlâ doğrulanmayan:** Play (PIE) içinde hiçbir tuşa basılmadı; ses duyulmadı; pozlama ve alan
  derinliği yalnızca resimlerde görüldü, ayarlanmadı.
- Linux'taki kontrollerin üçü de yeşil (aşağıda bölüm 3).

---

## 1. What the probe is

The probe is a small, temporary Unreal scene. C++ spawns all of it at runtime on the engine's
empty `/Engine/Maps/Entry` map. Its only job is to show, in one picture and one text file,
whether two parts work on a real engine:
- the C++ shell (`Sunturn/Source/Sunturn/Shell/`);
- the editor-time Python setup (`Sunturn/Content/Python/sunturn_setup`).

It has no game logic. The portable core is compiled into the module, but the shell uses only
`st_json` and `st_str` so far.

- **Editor Python setup**. It runs by itself after the editor loads. It imports 3 calibration
  meshes and 239 sounds, writes `Content/Sunturn/Data/gen_manifest.json`, and builds the optional
  materials (2 of 7 exist today). Log: `Saved/Logs/SunturnSetup.log`. The last line starts with
  `Sunturn setup finished:` and now ends with the elapsed time, e.g. `... 0 errors (46 s)`.
- **C++ shell**: game mode, director, player controller, canvas HUD, sky rig, camera rig
  (auto exposure, depth of field), instanced scenery and audio.
- **Data**: `Content/Sunturn/Data/probe.json` (layout, TR/EN texts).
- **Reference picture**: `previews/assets/cal/cal_scene_expected.jpg` (Blender, 1280×720,
  flat overcast light). Compare positions and sizes, not colours.

Keys (unchanged): A/D walk, Shift hurry, Tab+A/D / wheel / LB-RB turn the hour, F1 info, F2
quality, F5 reload data, F9 report + screenshot, F3 (engine key, kept) back to the lit view.

---

## 2. What the real engine has verified (2026-11-27)

### 2.1 Build: Unreal Engine 5.8.4 + MSVC 14.44 (REPORT §1-6)

| Item | Value |
|---|---|
| Engine | 5.8.4, changelist 58902052, `++UE5+Release-5.8`, installed at `D:\Epic Games\UE_5.8` |
| Toolchain UBT picked by itself | VS 2022, MSVC 14.44.35207 (VS 2026 / MSVC 14.52 is also installed and was not picked); Windows SDK 10.0.22621.0; `EngineIncludeOrderVersion.Unreal5_8` |
| First build from nothing | 49 actions (UHT, 15 shell + 28 Core `.cpp`, link). **Succeeded: 0 errors, 1 warning**, 134 s |
| The one warning | C4996 at `SunturnHUD.cpp(72,34)`: `FSlateFontInfo(const FString&, float, ...)` is `UE_DEPRECATED(5.6)`. Fixed in `80e775f` (the composite-font constructor with `MakeShared<FStandaloneCompositeFont>(...)`) |
| Second build (1 file) | **0 errors, 0 warnings**, 17 s |
| Auto-capture code (`24c4f5a`) | built first try, 0 warnings, 29 s incremental |
| Core | **no change needed**; all 28 Core files compiled with no diagnostic |
| The three `requires` checks | all three take the "available" branch on 5.8.4 (Slate font info, `FApp::GetGraphicsRHI`, public `PlayerInput->DebugExecBindings`). The report quotes the declarations from the real headers |

### 2.2 Automatic import on a real editor (REPORT §7, `SunturnSetup.log`)

- `Sunturn setup finished: 3 meshes, 239 sounds, 0 errors`. 242 files in 46 s. No WARN or ERROR
  lines in the setup log. No crash.
- Every mesh used the strategy `assettools_default` (Interchange), with Nanite off.
- All 239 sounds used `soundfactory`, **including every `.ogg`**. SoundFactory formats on 5.8.4:
  `wav, aif, aiff, ogg, flac, opus, mp3`.
- Real import layout: a glTF `X` imported to `/Game/Sunturn/Gen/Meshes/X` lands at
  `/Game/Sunturn/Gen/Meshes/X/X/StaticMeshes/X`, with sibling folders `Materials/` and
  `Textures/`. The manifest records these paths, and the shell found all of them
  (`lookups: 10 hits, 0 misses`, `missing: none`).
- Since then (not yet run on the real editor): strict JSON in the manifest (NaN / Infinity
  refused), non-finite bounds written as `0.0` with a warning, a quieter heartbeat, single-line
  intermediate manifests, the `(N s)` suffix. The test fake now defaults to the real 5.8.4 layout.

### 2.3 Runtime, observed in `-game` automatic runs (REPORT §13, §15)

No one pressed Play or any key. These facts come from 6 automatic `-game` runs at four hours,
each of which took its own F9 report and screenshot:
- The shell starts, the sky rig builds every part (`sun ok, moon ok, atmosphere ok, sky light ok,
  fog ok, clouds ok, post ok`), 117 static placements in 13 instanced groups, 2 local lights.
- `graphics RHI: D3D12 (SM6)`. Frame rate 132-141 fps at 1920×1080, Epic settings, Lumen with
  hardware ray tracing.
- The F9 report path works, and the screenshot is written (`shot showui` in `-game`).
- The calibration layout matches the reference (board, axes origin, the cubes at z = −3 and 0, to
  within about 3 px at 1920 wide).
- The HUD's engine-font fallback works, and every HUD panel draws. Turkish letters are correct.
- `-SunturnShotQuit` ends a `-game` run with exit code 0.

---

## 3. The Linux gate, and how to run it

Unreal cannot run on the Linux machine. The gate is a model of the engine, built from the facts
file. It now matches the real 5.8.4 build: `docs/ue_api_facts.json` holds every declaration the
report quotes, tagged `[real build 2026-11-27]`. The stubs are generated from that file.

| Check | Command (repo root) | What it does |
|---|---|---|
| Mock compile + lint | `bash native/mock_compile.sh` | Regenerates the stubs (`native/ue_stubs/gen_stubs.py`). Compiles the 15 shell `.cpp` files with clang++ and g++, each in two text modes, with `-Werror` (deprecated API is an error too). Files that use `requires` get a fifth "fallback" run with the guarded API hidden, so both branches still compile. Then `uht_lint.py` runs (UHT rules, includes vs Build.cs modules, ini keys vs the facts, ASCII, name collisions). |
| Self-test | `bash native/mock_compile.sh --selftest` | Injects 14 known mistakes (one per class of error) and checks that each one fails |
| Python setup | `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` | Runs `sunturn_setup` against a fake `unreal` module that behaves like 5.8.4 |

Results on this tree (run by this review):
- `mock_compile: all passed`: 15 files × 4 runs PASS, plus the 3 fallback runs PASS.
  The lint line is `uht_lint: 0 error(s), 8 warning(s)`. The warnings are 5 by-design gc-safety
  notes and 3 UNSURE ini lines.
- `selftest: 14 / 14 injected errors caught`.
- `Ran 59 tests in 2.158s` / `OK`.

How far the gate can be trusted:
- It models only the facts file. It cannot see MSVC-only warnings, UHT details, or anything at
  runtime.
- The facts file says which declarations were not quoted from the engine headers (KNOWN, not
  VERIFIED). Examples: `MakeShared`, `FPaths::Combine` / `GetPath`, the `FString` range-for
  iterators, the full Slate `FCanvasTextItem` overload, and the enum name `ECopyResult`.

Review checks (reverts tried on copies under `/tmp/sunturn-maint-gate/copy`):
- Turning off the `[[deprecated]]` emission in the stub generator → the self-test drops to
  13 / 14. The deprecation guard works.
- Removing `allow_nan=False` from `fileio.py` → 1 Python test fails. The NaN guard works.
- Setting the fake's default layout back to "flat" → 3 Python tests fail. The layout guard works.
- Making the stub `MakeShared` a declaration with no body → still **all green**, and a
  `MakeShared` call with a wrong argument passes the mock compile. With the body in place, the
  same call fails in all 4 normal runs. That body is guarded by no test (see risk 9).

---

## 4. What is STILL unverified

These are all runtime questions. The `-game` runs answered some of them only in part.

| Item | What we know | What is still open |
|---|---|---|
| HUD with the three TTF fonts | **Answered: they do not draw on 5.8.** On 5.8.4, `FCanvasTextItem` built from a file-only `FSlateFontInfo` never draws: `Font` is `Cast<UFont>(FontObject)`, which is null, so `HasValidText()` is false (CanvasItem.h:448-451, CanvasItem.cpp:859-862, 951-953). The fallback switches to the engine font, as designed. | The fix, TTFs imported as `UFont` assets and drawn through a `UFont*`, is not written yet. Whether that draws is unverified. |
| Exposure by hour | Seen in 4 pictures (section 6). | Not tuned and not judged by the owner. The values are still the hand calculation. Golden hour and morning were not captured. |
| Depth of field | Seen at noon: the foreground row is strongly blurred, the board is sharp. | Not measured against the 10 px target. Not seen in PIE. |
| Debug-key removal | In `-game` the ini had already emptied the list. The report line says `removed [], left [F3]`. | PIE was not tested (the editor's own bindings may differ). No key was pressed in any run, so F1/F2/F5/F9 were not tried by hand. |
| Sound | The log says `ambience bed amb_kap_dawn_chorus started` and `... amb_pro_crickets started`. | Nobody listened. Volume, looping and fades are unverified. |
| PIE in general | Not run. | `shot showui` inside PIE, F2 restore on Stop (minor item M3), setup still importing while PIE runs, `-SunturnShotQuit` in PIE (by source reading it only closes the PIE viewport). |
| Packaged build | Not made. | The cloud cook path in DefaultGame.ini (UNSURE). |

---

## 5. Remaining risks, most likely first

| # | Risk | Symptom | Planned fix |
|---|---|---|---|
| 1 | **The TTF fonts never draw (certain on 5.8.4).** | Engine font everywhere. The big title is soft (an engine font scaled to 76 px). F9 says `engine font (TTF drew nothing)`. | Python setup: import `title.ttf`, `ui.ttf` and `hand.ttf` as `UFont` assets and record them in the manifest. HUD: draw with `FCanvasTextItem(Pos, FText, const UFont*, Color)`, or with an `FSlateFontInfo` whose `FontObject` is that UFont. Remove the dead Slate file-font branch. Its `requires` guard now only tests the `FCanvasTextItem` overload, and the comment at `SunturnHUD.cpp:41` still calls it UNSURE. |
| 2 | **`cal_axes` and `cal_cube` render with the Default Material** (seen in every run). | The axis arrows are dark grey, not red/green/blue. The cubes are plain grey, with no checker and no label. Log: `missing usage flag InstancedStaticMeshes`. | First verify two things: the class of the imported material assets (probably Interchange material instances), and the `MaterialUsage` enum member, which is not in the facts. Then pick one: set the usage on the parent material in the setup and save it (only if the parent is our own asset); import as real materials; or draw the calibration meshes with a plain non-instanced `UStaticMeshComponent` in the shell. |
| 3 | **Intermittent GPU crash** (1 of 6 runs, first frames). | Start-up crash, `DXGI_ERROR_DEVICE_HUNG`, exit code 3. Breadcrumbs are in VSM projection for the unbatched local light, in parallel with the Lumen radiance cache. RTX 3090, driver 610.88, `r.Lumen.HardwareRayTracing = 1`. | Collect more runs. If it repeats: turn off HW ray tracing for Lumen in the project (software Lumen), and/or use non-VSM shadows for the local light, or delay creating the local lights by a few frames. The `-SunturnSafe` path is the owner's way out. |
| 4 | **Scenery covers the calibration view.** | The cubes at z = 4, 12 and 40 are hidden behind the dark back-row blocks. Big dark blocks and cone "trees" fill most of the frame. | Widen the back-row gap in `probe.json` (it must clear the line of sight to x ≈ 2..4 at z up to 40), or move that row behind z = 40. |
| 5 | **Exposure and grading look off** (section 6). | The day reads dull, with the shadowed blocks nearly black. Dusk ("blue hour") is almost the same as night. Dawn is murky plum. | Retune with the pictures: raise the sky-light / fill at noon, lower dawn fog, separate blue hour from night (bias and EV clamp). Capture golden hour and morning too. |
| 6 | **HUD text smears over bright, blurred backgrounds.** | The right half of "saatini kurardı" and "Kalite / Quality" look smeared (day, dawn). | Cause unknown. First test: dark backing panels behind the text. Then check whether the canvas is drawn before the upscaler / TSR. This may go away with real UFonts (risk 1). |
| 7 | **PIE behaves differently from `-game`.** | Debug keys still active, no screenshot, or the F2 changes survive Stop. | The owner's first manual Play with F9 (section 8), or an automated PIE capture. |
| 8 | **Asset-library folder fallback is wrong on 5.8.4.** | Only if the manifest is missing: every calibration mesh shows as a placeholder. | Add the guess `/Game/Sunturn/Gen/Meshes/<id>/<id>/StaticMeshes/<id>.<id>` in `SunturnAssetLibrary`. |
| 9 | **Gate gaps.** | A future shell change passes Linux and fails on MSVC. | Add a self-test mutation for wrong `MakeShared` arguments. Make the `FGCObject` stub abstract (`AddReferencedObjects`, `GetReferencerName`) and put it in `UObject/GCObject.h`, where the engine has it; today it is a concrete class in `Fonts/CompositeFont.h`. Add a fallback-branch mutation to the self-test. |
| 10 | **Packaged build has no clouds** (cook path UNSURE). | Only in a packaged build. | Fix the path when packaging is first tried. |

Smaller items:
- **M3**: F2 restore when the start scalability is custom (−1). The owner's PC is −1, so this
  applies here.
- The dial's phase names are English only (`noon`, `night`, `dawn`, `blue hour` from
  `SunturnProbeSky.cpp`). In-game text should be Turkish first.
- `cal_axes` has degenerate tangents on some faces (editor warning). This is an asset-pipeline
  item.
- `docs/KURULUM.md:487` and `:532` hard-code `C:\Program Files\Epic Games\UE_5.8`. On this PC the
  engine is on D:.

---

## 6. The first real pictures (`docs/handoff/pc_runs/2026-11-27/auto/`)

The four pictures are `day.jpg` (12.5), `night.png` (22.0), `dawn.jpg` (6.1, retry run) and
`dusk.jpg` (19.5). All are 1920×1080 from `-game`. Each has its F9 report next to it,
`SunturnDiagnostics-<tag>.txt`. I looked at each one next to `cal_scene_expected.jpg`.
`owner_play/` does not exist yet: there is no manual Play picture.

**What matches the reference**
- The board "ÖN · FRONT" is in the same place and size, sharp, and its colour chart and grey ramp
  are readable. The small leaf sits on top. The emissive square is white.
- The axes origin is where it should be, and the near cubes (z = −3 and 0) are in place.
  The camera framing is the same.
- The HUD draws completely in every picture: the title, the glyph line `ğüşıöçİĞÜŞÖÇâîû · — …`,
  the handwritten line "Dedem kasabanın saatini kurardı.", the clock dial with hour and phase,
  the TR+EN help lines, the six colour swatches with hex labels, and the quality line.
  Nothing is pink and no placeholder shows.

**What is wrong**
1. **Fonts.** Every text is the engine font. The 76 px title is visibly soft (risk 1).
2. **Axes and cubes have no material.** The gizmo arrows are dark grey, with no red/green/blue.
   The near cubes are plain dark-grey boxes, with no checker and no `cal_cube` label (risk 2).
3. **Missing cubes.** The cubes at z = 4, 12 and 40, which the reference shows receding to the
   right, are hidden by the big dark blocks of the back row (risk 4).
4. **The scenery dominates.** Large flat dark boxes, cones on cylinders and big spheres fill
   about two-thirds of the frame. They read as untextured grey primitives. At noon, with the sun
   high behind the camera, their faces are in shadow and almost black.
5. **Lale reads grey, not indigo.** Lale is the cylinder with a round head and a flat hat, left
   of the axes. The cause is not known. Possibly the tint material is not applied to the
   instanced groups, but no warning names it.
6. **The ground is coarse.** The ground shows a coarse grey speckle at noon (on the board's
   plane and behind it). In the reference it is flat. The cause is not known: Lumen / VSM noise,
   the 0.04 film grain, or the ground material. It needs a closer look.
7. **Exposure by hour.**
   - Day: sky blue with soft clouds and a hazy backdrop, but dull and contrasty overall.
   - Night: navy and readable. The board is perhaps too bright for night. The warm lamp at
     x ≈ −4 makes a clear pool. The lantern post at x = 6 shows only a faint head glow. No stars
     and no moon are in frame.
   - Dawn: pink-violet, heavy fog, dark plum silhouettes, murky.
   - Dusk / blue hour: very close to night, only slightly lighter blue.
8. **Smeared text.** HUD text over the bright, blurred background is smeared in the day and dawn
   pictures (risk 6).
9. **The emissive square has almost no glow.** There is none at noon and a slight one at night.

---

## 7. How the automatic capture works (commit `24c4f5a`, REPORT §13, §15)

Three command-line switches, read in `ASunturnDirector::BeginPlay`. The capture itself is in
`UpdateAutoShot()`, which is called from `Tick`:
- `-SunturnShot=<seconds>`: when the time since BeginPlay reaches this value, the F9 path runs
  once. That path writes `Saved/SunturnDiagnostics.txt`, takes `shot showui` and shows the
  notice.
- `-SunturnShotName=<tag>` (`[A-Za-z0-9_]` only): the report is also copied to
  `Saved/SunturnDiagnostics-<tag>.txt`.
- `-SunturnShotQuit`: 3 s after the capture, `QuitGame(..., EQuitPreference::Quit, false)` ends a
  `-game` run. In PIE it would only close the PIE viewport.

The command used on the PC (one run per hour; each took 46-54 s):

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -SunturnHour=<h>
  -SunturnShot=25 -SunturnShotName=<tag> -SunturnShotQuit -log
```

The screenshot lands in `Saved/Screenshots/WindowsEditor/ScreenShotNNNNN.png`. It is not renamed,
so the newest file belongs to the last run. 25 s was enough: the first picture already had every
real material, with no shader-compile placeholders.

---

## 8. Next steps

1. Fonts as `UFont` assets (risk 1) and the calibration-mesh material usage (risk 2). These are
   the two certain defects.
2. Clear the back-row line of sight (risk 4), then retune exposure from new captures, including
   golden hour and morning (risk 5).
3. One manual Play by the owner: no walking, press F9 at noon, turn to night, press F9 again, and
   say whether sound is heard. Store the result in `docs/handoff/pc_runs/<date>/owner_play/`.
   This closes risk 7 and the sound row.
4. If the GPU crash repeats, try software Lumen (risk 3).
