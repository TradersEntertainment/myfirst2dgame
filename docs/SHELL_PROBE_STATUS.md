# Shell probe status (after Round 3 of the PC run)

Written 2026-11-27, after the first real Unreal Engine build on the owner's PC and the maintenance
pass that followed it; **updated the same day after the PC helper's Round 3** (commits `07339e8`,
`17ee1aa`, `85820c9`, `6a8f926`, `2296122`, `c98ec65`, evidence commit `d6ae4db`) and the Linux-gate
catch-up that followed it. Evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md` (sections 1-16 and
R3.1-R3.8) and the files next to it (`auto/` = round 2 pictures, `auto3/` = Round 3 pictures).
Tree state of this update: HEAD `575a0a0` plus the working tree of the gate catch-up.

## Standing rule: catch the Linux gate up after every PC round

Every PC round changes the shell or the setup against the **real** engine, so it leaves the Linux
gate behind (after Round 3: `SunturnHUD.cpp` failed the mock compile in all four runs, the lint
rejected the two new ini lines, and the Python tests passed only because the new code returned
early in the fake). After **every** PC round, before any further shell change is handed to the
owner: fold every engine fact of the report into `docs/ue_api_facts.json` + `docs/UE_API_FACTS.md`
(engine file and line, "compiled with UE 5.8.4 / MSVC 14.44 on <date>"), teach the stubs and the
fake `unreal` module the same things strictly, add tests for the new behaviour, and get all three
checks (section 3) green again. A green gate that is behind the real engine is not a gate.

## Round 3 in short (Türkçe)

- **Yazılar artık gerçek TTF ile çiziliyor.** Her TTF dosyası için oyun çalışırken küçük bir
  `UFont` yapılıyor (kaydedilmiyor, içe aktarma yok). Başlık keskin, el yazısı satırı kendi
  yazı tipinde, Türkçe harfler doğru. F9: `TTF (runtime UFont)`.
- **Malzemeler instanced (çoğaltılmış) modellerde çalışıyor.** Kurulum, içe aktarılan her
  malzeme örneğine "instanced static mesh" kullanım bitini (bit 7) koyuyor. Eksen okları kırmızı /
  yeşil / mavi, küpler damalı ve etiketli. Artık `LogMaterial` uyarısı yok.
- **Yer tutucular renkli** (Lale çivit mavisi, evler krem, çatılar kiremit, ağaçlar yeşil).
- **Donanım ışın izleme kapalı** (`r.RayTracing=False`, `r.Lumen.HardwareRayTracing=False`);
  zaten hiç açık değilmiş. Ekran kartı donması 15 denemede 1 kez oldu, o zamandan beri olmadı.
- Beş otomatik çekimin hepsi (`-unattended`) kendiliğinden 0 koduyla bitti.
- **Hâlâ açık:** nadir donma; yıldızlar çizilmiyor; ışıklı karede parlama (bloom) çok zayıf;
  z = 40 küpü tahtanın arkasında (referans çizimde de); Play (PIE) içinde tuşlar hiç denenmedi.
- Linux kontrolleri Round 3'e yetiştirildi; üçü de yeşil (bölüm 3).

## Özet (Türkçe, ilk derleme)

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

### 2.4 Round 3: the probe's picture made technically right (REPORT R3.1-R3.8)

Five `-unattended -game` captures (`auto3/r3_day1.jpg` 12.5, `r3_golden.jpg` 17.5, `r3_dusk.jpg`
19.5, `r3_night.jpg` 22, `r3_dawn.jpg` 6.1), each with its F9 report; every run exited 0 by itself.

| Item | Now verified on the real engine | Evidence |
|---|---|---|
| HUD fonts | The three TTFs draw through one **run-time `UFont`** each (`FontCacheType = Runtime`, internal composite font = the file, `RF_Transient`, kept in a `UPROPERTY`), via `FSlateFontInfo(UFont*, Points)` + `FCanvasTextItem`. No font asset. | F9 `font title: TTF (runtime UFont); 76 px em drawn 92 px tall` (ui 18/26, hand 26/37); Slate log loads the TTFs from disk; pictures |
| Instanced-mesh material usage | The setup sets usage bit 7 (`MATUSAGE_InstancedStaticMeshes`) in `base_property_overrides` of every imported `/Game/` material instance, updates and saves it. Works for any future glTF asset. | setup log `instanced-mesh usage set on ...` (cal_axes, cal_board ×3, cal_cube); next `-game` run has no `LogMaterial` warning |
| Tinted stand-ins | Engine shapes and missing-asset boxes get a dynamic instance of our `tint_opaque` (`BaseColor`) per slot; BasicShapeMaterial's `Color` did nothing. | pictures (missing-asset pink not exercised: nothing was missing) |
| Line of sight | Near-row house at x = 3.5 removed (`probe.json` gap); cubes z = -3, 0, 4, 12 and the board fully visible. | pictures |
| Ray tracing | Never active (the round-2 value 1 was the cvar default); now pinned off, live 0. | log `Ray tracing is disabled ... (r.RayTracing=0)`; F9 |
| Stability | 5 consecutive dawn captures + 5 more, all exit 0; 1 hang in 15 `-game` runs over the day, none since the pin. Evidence, not proof. | REPORT R3.1 |
| `-unattended` | A crash writes its report to `Saved/Crashes` without a dialog; nothing waits for the owner. | engine source (`App.cpp:274-279`, `WindowsPlatformCrashContext.cpp:777, 977`) |
| Frame rate | day 135.7, golden 140.5, dusk 129.2, night 130.8, dawn 133.6 fps (1920×1080). | F9 |

---

## 3. The Linux gate, and how to run it

Unreal cannot run on the Linux machine. The gate is a model of the engine, built from the facts
file. It now matches the real 5.8.4 build: `docs/ue_api_facts.json` holds every declaration the
report quotes, tagged `[real build 2026-11-27]`. The stubs are generated from that file.

| Check | Command (repo root) | What it does |
|---|---|---|
| Mock compile + lint | `bash native/mock_compile.sh` | Regenerates the stubs (`native/ue_stubs/gen_stubs.py`). Compiles the 15 shell `.cpp` files with clang++ and g++, each in two text modes, with `-Werror` (deprecated API is an error too). Files that use `requires` get a fifth "fallback" run with the guarded API hidden, so both branches still compile. Then `uht_lint.py` runs (UHT rules, includes vs Build.cs modules, ini keys vs the facts, ASCII, name collisions). |
| Self-test | `bash native/mock_compile.sh --selftest` | Injects 17 known mistakes (one per class of error, incl. wrong `NewObject` / `FSlateFontInfo` argument lists since the Round 3 catch-up) and checks that each one fails |
| Python setup | `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` | Runs `sunturn_setup` against a fake `unreal` module that behaves like 5.8.4 |

Results on this tree (Round 3 catch-up, final run):
- `mock_compile: all passed`: 15 files × 4 runs PASS (clang++ / g++ × wide / format), plus the 2
  fallback runs PASS (`SunturnHUD.cpp` no longer uses `requires`). The lint line is
  `uht_lint: 0 error(s), 8 warning(s)` (5 by-design gc-safety notes, 3 UNSURE ini lines).
- `selftest: 17 / 17 injected errors caught`.
- `Ran 70 tests in 3.336s` / `OK` (59 before the catch-up).

What the Round 3 catch-up changed in the gate:
- Facts: every Round 3 declaration with its engine file and line (`[real build 2026-11-27, round 3]`),
  the two ini lines, `r.RayTracing`, the Python names of the usage fix, the `-unattended` notes.
- Stubs: run-time font API, `RF_Transient`, corrected `CreateDynamicMaterialInstance` /
  `SetVectorParameterValue`, `UMeshComponent::GetNumMaterials`; `FGCObject` is now abstract with its
  two pure virtuals in `UObject/GCObject.h` (gate-review finding); the Slate `FCanvasTextItem`
  overload is no longer `requires`-guarded (the HUD calls it directly).
- Self-test: three new cases prove that a wrong argument list to the `NewObject<UFont>(...)` call and
  to the `FSlateFontInfo(UFont*, ...)` constructor the shell uses is caught (gate-review finding; the
  shell no longer calls `MakeShared`).
- Python: the fake `unreal` module now has a faithful `MaterialInstanceConstant` (struct
  `base_property_overrides` returned as a copy, int flags only through get/set_editor_property, the
  5.8.4 pre-fix values 262144 / 38010881, parent `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque`)
  and `MaterialEditingLibrary.update_material_instance`; 11 new tests cover `allow_instancing`. Two
  package changes: a failed update now puts the old flags back (otherwise the save phase would save an
  instance that only looks fixed and nothing would retry it), and meshes whose instances are all fixed
  are marked in `Saved/SunturnImportState.json` (`"instancing_done"`), so editor starts no longer load
  every mesh (REPORT R3.3 suggestion). A missing, broken or older state file only means one extra check.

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
| HUD with the three TTF fonts | **Answered in Round 3: they draw** through run-time UFonts (section 2.4). | The missing-TTF fallback path (engine font) was not exercised in Round 3. |
| Exposure by hour | Seen in 5 pictures of Round 3 (section 6b), noon values measured (REPORT R3.7): no clipping. | Not tuned and not judged by the owner. Morning not captured. |
| Stars | The mood table has a `stars` channel and `SunturnProbeSky.cpp` copies it to `StarVisibility`, but **nothing reads it**: the night sky is uniform navy. | Needs a star layer (sky-dome material): a new feature. |
| Emissive bloom | The board's emissive square is the brightest thing at night but barely blooms (`EmissiveStrength` 10, scaled 0.3 + 0.7 · lamp). | Why it renders like a scene value of 1-2 is unknown (which parameter the Interchange parent multiplies, MID override, glTF emissive units). |
| Depth of field | Seen at noon: the foreground row is strongly blurred, the board is sharp. | Not measured against the 10 px target. Not seen in PIE. |
| Debug-key removal | In `-game` the ini had already emptied the list. The report line says `removed [], left [F3]`. | PIE was not tested (the editor's own bindings may differ). No key was pressed in any run, so F1/F2/F5/F9 were not tried by hand. |
| Sound | The log says `ambience bed amb_kap_dawn_chorus started` and `... amb_pro_crickets started`. | Nobody listened. Volume, looping and fades are unverified. |
| PIE in general | Not run. Every capture so far is `-game`; no key was ever pressed in Play-in-Editor. | `shot showui` inside PIE, F2 restore on Stop (minor item M3), setup still importing while PIE runs, `-SunturnShotQuit` in PIE (by source reading it only closes the PIE viewport). |
| Packaged build | Not made. | The cloud cook path in DefaultGame.ini (UNSURE). |

---

## 5. Remaining risks, most likely first

| # | Risk | Symptom | Planned fix |
|---|---|---|---|
| 1 | ~~The TTF fonts never draw~~ — **closed in Round 3** (run-time UFont). | — | — |
| 2 | ~~`cal_axes` / `cal_cube` render with the Default Material~~ — **closed in Round 3** (usage bit 7 on the imported instances). | — | — |
| 3 | **Rare GPU hang at start-up** (1 in 15 `-game` runs on 2026-11-27, none since ray tracing was pinned off; it happened with **software** Lumen — hardware ray tracing was never active). | Start-up crash, `DXGI_ERROR_DEVICE_HUNG`. Breadcrumbs (round 2) in VSM projection for the local light, in parallel with the Lumen radiance cache. RTX 3090, driver 610.88. | Keep collecting runs. Next suspects: VSM + Lumen on the first frames, the driver. Options: non-VSM shadows for the local light, or create the local lights a few frames later. `-SunturnSafe` is the owner's way out. |
| 4 | **The z = 40 cube is hidden behind the board** — in the reference layout itself (`build_cal.py` `PROBE`, `GAME_CAM`: it projects to x 1059-1081, y 478-500, inside the board; `cal_scene_expected.jpg` shows 4 cubes too). The z = 4 and 12 cubes are visible since Round 3. | 4 cubes instead of 5. | A calibration-layout decision for the director: e.g. the far cube at x ≈ 3.5, and the reference render rebuilt with it. |
| 5 | **Exposure and grading look off** (section 6). | The day reads dull, with the shadowed blocks nearly black. Dusk ("blue hour") is almost the same as night. Dawn is murky plum. | Retune with the pictures: raise the sky-light / fill at noon, lower dawn fog, separate blue hour from night (bias and EV clamp). Capture golden hour and morning too. |
| 6 | **HUD text smears over bright, blurred backgrounds.** | The right half of "saatini kurardı" and "Kalite / Quality" look smeared (day, dawn). | Cause unknown. First test: dark backing panels behind the text. Then check whether the canvas is drawn before the upscaler / TSR. This may go away with real UFonts (risk 1). |
| 7 | **PIE behaves differently from `-game`.** | Debug keys still active, no screenshot, or the F2 changes survive Stop. | The owner's first manual Play with F9 (section 8), or an automated PIE capture. |
| 8 | **Asset-library folder fallback is wrong on 5.8.4.** | Only if the manifest is missing: every calibration mesh shows as a placeholder. | Add the guess `/Game/Sunturn/Gen/Meshes/<id>/<id>/StaticMeshes/<id>.<id>` in `SunturnAssetLibrary`. |
| 9 | **Gate gaps.** | A future shell change passes Linux and fails on MSVC. | Done in the Round 3 catch-up: wrong-argument mutations for `NewObject` / `FSlateFontInfo`, `FGCObject` abstract in `UObject/GCObject.h`. Still open: a fallback-branch mutation in the self-test. |
| 11 | **Stars are not drawn.** | Night sky is uniform navy. | A star layer that reads `StarVisibility` (new feature). |
| 12 | **Weak emissive bloom.** | The emissive square is white but has almost no glow at night. | Find which scalar the Interchange parent multiplies (REPORT R3.7 numbers). |
| 10 | **Packaged build has no clouds** (cook path UNSURE). | Only in a packaged build. | Fix the path when packaging is first tried. |

Smaller items:
- **M3**: F2 restore when the start scalability is custom (−1). The owner's PC is −1, so this
  applies here.
- ~~The dial's phase names are English only~~ — fixed in the Round 3 catch-up (not yet built on
  the PC): the dial shows the Turkish name (`gece`, `mavi saat`, `şafak`, `sabah`, `öğle`,
  `altın saat`, `alacakaranlık`), the F1 overlay's hour line adds the English one in brackets.
- The quality line "Kalite / Quality ..." (top right) overlaps the right end of the title plate in
  every Round 3 picture.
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

## 6b. The Round 3 pictures (`docs/handoff/pc_runs/2026-11-27/auto3/`)

I looked at all five (`r3_day1`, `r3_golden`, `r3_dusk`, `r3_night`, `r3_dawn`) next to
`previews/assets/cal/cal_scene_expected.jpg`. The reference is a flat, grey studio render of the
calibration set alone; the real pictures put the same set into the probe village under a real sky,
so compare positions and sizes, not colours.

**What now matches the reference**
- The board "ÖN · FRONT" is in the same place and size, with its colour chart (red / green / blue,
  grey, orange, navy), grey ramp, emissive square and the leaf on top. Its small print is too small
  to read at 1920 wide (the headings read).
- The axes have their colours: red X, green Y, blue Z, at the expected origin.
- The cubes are checkered and labelled `cal_cube`, receding to the right as in the reference. Four
  cubes are visible (z = -3, 0, 4, 12) — exactly the four the reference shows; the z = 40 cube is
  behind the board in both (risk 4).
- The text is crisp: the spaced serif title "SUNTURN · GÜNDÖNDÜ", the glyph line
  `ğüşıöçİĞÜŞÖÇâîû · — …`, the handwritten line "Dedem kasabanın saatini kurardı." in the hand face,
  the TR+EN help lines and the hex labels. No smear, even over the bright noon sky.
- Stand-ins have colour: Lale indigo with a straw hat, houses cream, roofs terracotta, tree crowns
  green, trunks brown, lantern post dark, ground green, path sand. Nothing is pink or missing.

**What is still off (looking, not measuring)**
- The dial label is English (`noon`, `golden hour`, `blue hour`, `night`, `dawn`) — fixed since in
  the tree, waiting for a PC build.
- Depth of field blurs everything behind the board strongly (trees, houses, the backdrop cones); the
  reference has no blur. Intended look, but not yet judged against the 10 px target.
- Golden hour (17.5) reads as a dim red-brown scene: warm low light from the left and the lamp pool
  are there, but tree crowns are near-black silhouettes and the board is darkish.
- Blue hour (19.5) is deep blue and readable, but still only slightly lighter than night; the warm
  candle pool at x ≈ -4 reads well; the lantern head barely glows.
- Night (22): dark navy, readable; **no stars**; the emissive square is white but has almost no bloom.
- Dawn (6.1): pink-violet haze with dark plum silhouettes, the sun at the left horizon; readable but
  murky, as before.
- The quality line top right overlaps the title plate (all five pictures).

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

1. PC: build this tree once (the Turkish dial names, the setup's state mark and flag roll-back are
   not built yet) and take one capture; then catch the Linux gate up again (standing rule above).
2. Decide the calibration layout for the z = 40 cube (risk 4) and rebuild the reference with it.
3. Stars (risk 11) and the emissive bloom (risk 12), then exposure tuning from captures incl. morning.
4. One manual Play by the owner: press F9 at noon, turn to night, press F9 again, say whether sound
   is heard. Store it in `docs/handoff/pc_runs/<date>/owner_play/`. This closes risk 7, the PIE key
   handling and the sound row.
5. Keep counting `-game` runs for the start-up hang (risk 3).

---

## 9. Light maquette ("Saat Bahçesi", demo 1) — added 2026-11-27, not yet built on the PC

A test rig for the mechanic, never a demo of the game (DIRECTOR_NOTES 2.1). Brief:
`docs/handoff/briefs/demo1_hour_garden.md`; PC round: `docs/handoff/briefs/demo1_pc_round.md`.

- **Logic** (`Shell/Demo/st_demo.h`, `st_demo_rules.cpp`, `st_demo_game.cpp`, namespace `stdemo`): portable
  C++17/20 under TECH_SPEC 4.1 (lint_core clean), fixed 1/120 s steps, no allocation per step, deterministic.
  Tested natively by `make -C native/demo test` (gcc17, gcc20, clang17, clang20, clang ASan+UBSan: 28 tests,
  493 checks, plus the scripted play-through compared byte for byte with `native/demo/playthrough.txt`).
  Diagrams of the states: `previews/demo1/*.png` (`make -C native/demo previews`).
- **Shell**: the probe runs the demo when `probe_demo.json` says `"demo": "hour_garden"` or with
  `-SunturnDemo`; `-SunturnDemoState=<start|t0d|t1|t2|t0n|t3|t4|t6|foil>` starts in an authored state (F5
  restarts it); `-SunturnNoHud` draws no HUD. E / gamepad X and Q / gamepad Y are polled as levels with a
  one-frame latch. Things and actors are engine shapes (tint material, chalk white and brass) scaled by the
  logic's per-state weights; lit windows, lantern glass and motes are camera-facing quads with the glow
  enhancement (spheres in the tint material without it); pool lights are point lights (colour 70 % band over
  candle warm, at most three shadowed, decided by the logic). `probe.json` is unchanged.
- **Gate**: mock compile all passed (17 files x 4 runs, 2 fallback runs), self-test 17/17, Python 70 tests OK,
  `make -C native test` 6 configurations passed. No new engine API (first shell uses of `EKeys::E/Q`,
  gamepad face buttons, `ClearInstances`, `SetScalarParameterValue`, `TCHAR_TO_UTF8`, `ToFColor`, all
  already KNOWN / VERIFIED in the facts).
- **Unverified (everything Unreal-side)**: that it builds with MSVC; that the glow quads face the camera
  (pitch -90) and are bright enough by day; ISM rebuild per frame cost; `FParse::Param("SunturnDemo")`
  matching; `-fullscreen` in `Oyna.bat`; gamepad face-button names at run time; exposure of a white scene.
- **After PC round 8 (2026-11-27, `docs/handoff/pc_runs/2026-11-27/replay1/REPORT.md`)**: the night defaults are the
  values the helper measured in the real engine, `glow.exposure_ev_night` 0.8 and `garden.lamps.cd` 4 (compiled
  defaults `st_demo.h` / `SunturnProbeDemo.cpp`, generator `make_probe_demo.py`, `probe_demo.json`; the replay's
  digests leave light values out, so the record and the play-through did not change). The prompt row sizes its
  panel to its words and wraps when it must (`stdemo::prompt_layout` in `st_demo.h`; three prompts overflowed the
  fixed 800 px panel at 1920 x 1080 in `a_09_three_hours.jpg`); test `prompt_row_fits` on the layout numbers.
  Unverified: the 0.52 em width estimate against the real font (the engine measured 0.45 em).

## 10. Feel lab strip, phase A ("his laboratuvarı") — added 2026-11-27 (night), not yet built on the PC

A test rig for movement (the body of ACTION 2.3 / A1), never a demo of the game. Brief:
`docs/handoff/briefs/feel_lab.md`; PC round: `docs/handoff/briefs/feel_lab_pc_roundA.md` (phase 0's
`feel_lab_pc_round0.md` can run in the same session). Started by `Sunturn/Hisset.bat`
(`-game -fullscreen -SunturnProbeFile=probe_feel`).

- **Logic** (`Shell/Demo/st_feel_lab.h/.cpp`, namespace `stdemo`; the body itself is core: `Core/st_body`,
  `Core/st_feel`, `Content/Sunturn/Data/feel.json`): the strip (zone 1 in full: a 0.6 m wall, 3 x 0.18 m steps, a
  1.2 m ledge, a 2.4 m gap over a lower path, 2.2 m and 1.6 m drops, a void with a safe foothold; zones 2 and 3 as
  white set dressing only), its collision (CORE_DELTA 10.2), the update loop at fixed 1/120 s steps with press
  edges latched to the first step of a frame, the mannequin's Tier 0 blocked poses and one spring-chain coat tail
  (presentation only: the body is bit for bit the bare `st::step_body`, tested), the camera (21 m, FOV 24.7,
  re-centre on landing, never following the arc; Up / d-pad up switches to 15 m), the F1 lines, keys 1-5 (the two
  blind choices of the director's decision 2: 1 / 2 the run-up 0.11 / 0.14 s, 3 / 4 / 5 the jump length 2.25 /
  2.5 / 2.8 m; the lab starts on 1 + 4; only F1 names them), F5, E / pad B back to the start, the rumble page as a mode (the body gets no input while it is open),
  and records (`sunturn_feel_replay 1`, written with `st_demo_replay`'s number helpers). Tested natively by
  `make -C native/demo test` (five configurations: 20 feel tests, the play-through `feel_playthrough_A.txt` and its
  record compared byte for byte, the committed record replayed and re-written byte for byte, `probe_feel.json`
  equal to what `feel_tool probe-json` writes, the play-through twice and its record once under `--trace feel`
  giving byte-equal body traces). Diagrams (phase A's set: strip, arcs per length choice, landings, route):
  `previews/feel_lab/*.png` (`make -C native/demo feel_previews`). The owner-facing words (HUD, `Hisset.bat`,
  KURULUM 13) name keys only, never what the body can do; the rumble page shows patterns as numbers.
- **Shell**: `SunturnProbeDemo.cpp` runs the lab through the garden's entry points when `probe_feel.json` says
  `"demo": "feel_lab"` (load / F5, update, HUD, replay); the mannequin is engine shapes (cube, cylinder, sphere)
  with tints from the file; the strip is `probe_feel.json`'s statics; the rumble page's levels go to
  `Frame.Rumble`. The owner's session is written to `Saved/SunturnFeel_<date>.txt` every 10 s, on F5, in
  `ASunturnDirector::QuitThroughEngine` (Esc, `-SunturnShotQuit`) and in `EndPlay` (window close): a quit keeps the
  last seconds and a ten-second session leaves a whole record. The pad's stick reaches the lab raw
  (`FSunturnInput::LabStickX/Y`, keys apart in `LabKeysX`) and is shaped by the portable `stdemo::StickShaper`
  (ACTION 2.2: circular deadzone 0.30, length clamp, 3-step blowback filter; tested natively).
  `-SunturnDemoReplay=<file>` with `-SunturnProbeFile=probe_feel` plays a lab record (one step per rendered frame,
  a still and a capture at every mark, the digest checked as for the garden); `-SunturnDemoReplayKeys` sends its
  levels through the controller (`SunturnDirectorDemo.cpp`). `SunturnHUD.*` and the player controller are unchanged.
- **Gate (Linux)**: see the close-out report `docs/handoff/reports/feel_lab__0A_final.md` for the last gate lines.
  New engine names: `EKeys::Four`, `EKeys::Five` (KNOWN, the number row as `One`-`Three`).
- **Unverified (everything Unreal-side)**: that it builds with MSVC (the new portable files included); the
  mannequin's shapes and rolls (`MakeRotation` roll about Z, the centred-pivot lift along the rotated up axis);
  `FDateTime::Now().ToString()` as a file-name word; that `EndPlay` runs on a window close and the record is
  written before the process ends; `SaveStringToFile` into `Saved/` every 10 s; the digest of the
  engine replay (positions rounded to millimetres, events within 2 mm); the 21 m framing on the white strip by day.

## 11. Feel lab strip, phase B ("his laboratuvarı": strike and plant) — added 2026-11-28, not yet built on the PC

The strike, the plant and their feedback (ACTION 2.5, 2.6, A2, A3, A8, A9, A10.3, 6.1-6.5) on zone 2 of the same
strip. PC round: `docs/handoff/briefs/feel_lab_pc_roundB.md`. Still started by `Sunturn/Hisset.bat`.

- **Logic**: the strike and the feedback are core (`Core/st_strike.*`, `Core/st_strike_events.h`, `Core/st_feedback.*`,
  numbers in `feel.json` "strike" and "feedback"). The lab (`Shell/Demo/st_feel_lab.*`) builds zone 2 as an
  `st::StrikeWorld` (six lamp posts in the layout of ACTION 2.6, four bollards, a cold bell, two swinging signs, a
  walking pigeon; `probe_feel.json` "strike"), steps `st::step_strike` after the body with the same input inside the
  hit-stop clock of `st_feedback` (a frozen step calls `hold_body` / `hold_strike`), and maps the outputs to what the
  shell already draws. Records are format 2 (`sunturn_feel_replay 2`: the hit-stop setting, strike and feedback
  tunes, strike events); format-1 records (phase A) still replay, with the strike layer off. Tested natively by
  `make -C native/demo test` (`feel_b_tests`, `feel_playthrough_B.txt` and its record, the replay, `--trace feel`).
- **Shell** (`SunturnProbeDemo.cpp`, `SunturnProbe.h`, and two small edits in phase B's closing round named below):
  a session now starts at zone 2's west end (x 53.3; `-SunturnFeelPhase=A`, `Hisset.bat A`, keeps rounds 0 and A
  as they were: zone 1's start, the strike layer off, format-1 records); `FeelLab::world_view` gives zone 2's moving parts (lanterns, the bell, the signs swinging on their
  pivots, the pigeon) as `Out.Dynamics` with ids 300+, its light as glow quads (`DemoGlows`, ids 600+: lit flames in
  their hour's colour and a warm core, the pole's flame at its tip, the 2-frame glint of A9.3 on a target entering
  reach, the soft glint of a plant point ahead, the 2-frame emissive flash of 6.5 on a struck polished spot) and
  the lit lamps' point lights (`Out.Lights`, ids 5100+, no shadows). The still iron (posts, bars, crowns, brackets,
  bollards, gallows, brass fittings and their polished patches) is `probe_feel.json`'s statics. The two motor levels
  per frame come from the feedback mixer through `FeelLab::rumble()` into `Frame.Rumble` (the force-feedback branch
  of phase 0); the camera kicks and the bell's trauma shake move the lab camera's position and target (the roll of
  6.3 is not sent: `FSunturnCameraState` has no roll). Strike events and feedback cues are logged
  (`lab 1.23s: contact port flame_gives (post_2.port) ...`, `lab feedback: sub-bass 62 Hz 96 ms ...`): the sub-bass
  layer and the swell of 6.5 have no sound of their own yet; a **stand-in contact click** (`ui_select`, the garden's
  verified one-shot `USunturnAudio::PlayUi`) plays once per contact pattern and once per delayed flash, so the
  refusal's "no" clicks twice (`FSunturnProbe::GetFeelSounds`, played by `ASunturnDirector::Tick`). The controller
  already read J / LMB / pad X, K / RMB / F / pad LB, S and Space / pad A; its stick-down cone now calls the core's
  `st::stick_in_down_cone` (the natively tested one) instead of an inline copy of the formula.
- **No new engine API**: the mock compile needs no new fact.
- **Unverified (everything Unreal-side)**: the MSVC build of `st_strike`, `st_feedback` and the lab's phase B code;
  the replay of `feel_playthrough_B_replay.txt` in the engine within its digests and 2 mm; the swinging parts' rolls
  about their pivots (`MakeRotation` roll about Z, the centred-pivot lift); the glow quads' size and brightness at
  21 m by day; the pad's two motors playing the mixer's levels; whether the next strikable thing can be named from a
  still at the real camera.
