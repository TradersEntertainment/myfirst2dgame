# SUNTURN — Technical Specification

Read this fully before writing anything. It is the contract between all contributors.
Creative intent lives in `docs/GAME_BIBLE.md`; look and feel in `docs/ART_DIRECTION.md`.

---

## 0. The situation that shapes everything

- The game ships as an **Unreal Engine 5 C++ project** (target: UE 5.5 or newer, Windows first).
- **Unreal cannot run in the environment where this project is developed** (cloud Linux box,
  no GPU, no engine). The owner compiles and runs it on their own PC. Every Unreal-side mistake
  costs a slow human round-trip. So:

  1. **The game is a portable C++17 core** with zero Unreal includes. It is compiled, unit-tested
     and fully play-simulated here with g++/clang. It owns *all* logic: data loading, rail
     movement, puzzles, time/sky model, puppet animation, camera, UI layout, audio decisions, save.
  2. **Unreal is a thin shell**: it loads files, forwards input, and mirrors the core's per-frame
     `FrameView` onto components (meshes, lights, sky, fog, post, audio, canvas HUD).
  3. **Content is engine-agnostic**: glTF meshes, OGG/WAV audio, JSON data. It is produced and
     *visually verified here* with Blender (bpy + Cycles) rendering the same data the game uses.
  4. **Everything in Unreal degrades gracefully.** Missing asset → placeholder + log line.
     Failed custom material → Epic's stock glTF material. The game must boot and be playable
     even if every "enhancement" fails.
  5. **Diagnostics are a feature**: a calibration chapter, an on-screen debug overlay and a
     written diagnostics report make one screenshot / one text file enough to fix problems.

---

## 1. Repository layout and ownership

```
/CLAUDE.md                       project rules for agents
/README.md                       owner-facing quick start (Turkish first)
/docs/                           bible, art direction, this spec, generated references
/Sunturn/                        ← the Unreal project root
    Sunturn.uproject
    Config/                      Default*.ini
    Source/Sunturn.Target.cs, SunturnEditor.Target.cs
    Source/Sunturn/Sunturn.Build.cs
    Source/Sunturn/Core/         PORTABLE CORE (no Unreal includes, namespace st)
    Source/Sunturn/Shell/        Unreal glue (the only place Unreal headers appear)
    Content/Python/              init_unreal.py + sunturn_setup package (editor-time import)
    Content/Sunturn/Data/        runtime data read as plain files (JSON, TTF)
        chapters/<id>.json
        rigs/<id>.json  clips/<id>.json
        loc/tr.json  loc/en.json
        assets.json              asset catalogue (from sidecars)
        audio.json               audio catalogue
        fonts/*.ttf
    SourceAssets/                import sources (NOT Unreal assets)
        meshes/<set>/<assetId>.glb
        audio/<category>/<id>.ogg|.wav
    (Content/Sunturn/Gen/ is created on the owner's machine by the import script; git-ignored)
/native/                         native build of the core: Makefile, tests, st_sim CLI, tools
/pipeline/                       content production (Python)
    cozykit/                     Blender toolkit (modelling, baking, export, preview, validate)
    assets/<set>/*.py            asset generator scripts (one set per chapter + shared sets)
    chapters/<id>/               chapter build scripts → Content/Sunturn/Data/chapters/<id>.json
    previz/                      renders chapter JSON / sim frame dumps with Blender
    audio/                       audio generation + synthesis scripts
    ui/                          rasteriser for the core's UI draw list (PIL)
/previews/                       small JPGs for humans: asset contact sheets, chapter previz
```

Ownership: every task is given directories it may write. **Do not write outside them.**
**Never run git commands that change state** (no add/commit/push/checkout/stash/reset) — the
main session integrates and commits. Reading (`git status`, `git diff`, `git log`) is fine.

---

## 2. Environment

- Python env with Blender: `/opt/sunturn/venv/bin/python` (bpy 5.3, numpy, scipy, pillow,
  soundfile, fonttools, jsonschema). Cycles **CPU** only; there is no GPU and no EEVEE.
  Recreate with `pipeline/setup_env.sh` if missing.
- The machine has 4 CPU cores and 15 GB RAM shared by several agents. Be considerate:
  set `scene.render.threads_mode='FIXED'; scene.render.threads=2` for renders, keep preview
  renders ≤ 1280×720 and ≤ 64 samples with denoising, never leave processes running.
- Compilers: g++ 13, clang 18, make, cmake. Node 22. ffmpeg/ffprobe.
- Network: PyPI/npm, `raw.githubusercontent.com`, `dev.epicgames.com/documentation/...python-api/`
  (static HTML, usable with curl) and `api.elevenlabs.io` (authenticated by the proxy — send any
  dummy key) are reachable. Unreal itself is not obtainable. Do not try to download it.
- Scratch work goes under `/tmp/sunturn-<yourtask>/`, not into the repo.

---

## 3. Coordinates and units (memorise this)

**Scene space S** — used by all JSON data and by the core:
- metres; `+X` = screen right (direction of travel); `+Y` = up; `+Z` = depth **into** the screen
  (away from the camera). The camera sits at negative Z looking toward +Z. (Left-handed.)
- Depth layers by convention: `fore` z ∈ [−7, −1.5] (between camera and path, blurred);
  `play` z ∈ [−1.5, 1.5]; `near` z ∈ [1.5, 8]; `mid` z ∈ [8, 60]; `far` z ∈ [60, 600].
- **Yaw** `θ` (degrees) rotates about +Y. At θ = 0 an asset's front faces the camera (−Z).
  Positive θ turns the front toward +X (screen right). General rotations are unit quaternions
  `[x, y, z, w]` in S, applied as `v' = q v q*`.
- Time of day: `hour` ∈ [0, 24) as a float.

**Blender / asset authoring space B** (right-handed, Z up): `B = (S.x, S.z, S.y)`.
An asset is modelled with `+X` right, `+Z` up and its **front toward −Y**. Origin on the ground
at the footprint centre unless the sidecar says otherwise. Scale 1 unit = 1 m. Transforms applied.
Blender `rotation_euler.z = +θ`.

**Unreal space U** (cm, left-handed, Z up): `U = 100 · (S.x, −S.z, S.y)`.
- Position: `U.X = 100·S.x`, `U.Y = −100·S.z`, `U.Z = 100·S.y`.
- Quaternion: `q_U = (q.x, −q.z, q.y, q.w)`. Scale: `(s.x, s.z, s.y)`. Yaw-only: `FRotator(0, −θ, 0)`.
- The camera therefore sits at +U.Y and looks toward −U.Y, and +U.X is screen right.
- Epic's glTF importer maps Blender-exported glTF to `U = 100·(B.x, −B.y, B.z)`, which is the
  same thing. This is the single blind assumption; the calibration chapter exists to check it.

The core exposes `st::to_ue_*` conversion helpers with unit tests against the matrix form.
Nobody else re-derives these.

---

## 4. The portable core (`Sunturn/Source/Sunturn/Core/`, namespace `st`)

### 4.1 Hard rules (the core is compiled by MSVC inside Unreal — we cannot test that here)
- C++17 that also compiles as C++20. Only the C++ standard library. **No Unreal includes.**
- **No exceptions, no RTTI** (`throw`, `try`, `dynamic_cast`, `typeid`, `std::any` are banned).
  Errors are returned as values and reported through a log callback.
- No iostream, no `<filesystem>`, no threads, no `<regex>`, no `<random>` (own PCG), no locale.
  File access goes through a `FileLoader` callback supplied by the platform.
- **Locale-proof:** never use `strtod`, `atof`, `stod`, `sscanf`, `printf("%f")`, `tolower`,
  `toupper`, `isalpha` & friends. The owner's PC runs a Turkish locale (decimal comma, dotless ı).
  Use the core's own ASCII helpers and number parse/format.
- **Naming:** types `CamelCase`; functions, methods, variables `snake_case`; enumerators
  `CamelCase`; **no ALL_CAPS identifiers and no macros** (Windows/Unreal headers define hundreds).
  Banned identifiers anywhere: `check`, `verify`, `ensure`, `near`, `far`, `small`, `min`, `max`
  (as unqualified calls — use `st::min_of`/`st::max_of`), `interface`, `PI`, `TEXT`, `IN`, `OUT`,
  `ERROR`, `DELETE`, `TRUE`, `FALSE`, `NULL`, `BOOL`, `unix`, `linux`.
- Fixed-width ints from `<cstdint>` with `std::` prefix. `float` for runtime math, `double`
  only inside the JSON number parser. No `long`. No `size_t` ↔ `int` implicit conversions.
- `#if` only on macros that are always defined (prefer `#ifdef`). Include guards via `#pragma once`.
- No file-scope `static` data that needs dynamic initialisation; no global constructors.
- One header never includes a .cpp-private header of another module; no circular includes.
- Deterministic: same inputs → same outputs. All randomness through seeded `st::Rng`.
- Must build warning-free with **both** g++ and clang using
  `-std=c++17` and `-std=c++20`, `-fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow
  -Wundef -Wconversion -Wsign-conversion -Wfloat-conversion -Wdouble-promotion -Werror`.
- Performance: one `update` + `frame` must take < 0.5 ms for a 300 m chapter on a desktop CPU;
  no per-frame heap churn in steady state where practical.

### 4.2 Shape
`st::Game` is the facade the platform talks to:

```
init(FileLoader, LogSink, Settings)         load catalogues, loc tables, save file text
load_chapter(id)                            parse + validate chapter, build world
update(dt, InputState)                      advance simulation (fixed 1/120 s sub-steps)
frame() -> const FrameView&                 everything the platform must show this frame
drain_events() -> AudioCmd[], PlatformCmd[] sounds to play, save text to write, quit, etc.
```

`FrameView` (all in scene space S):
- `chapter_static`: static placements (asset id + transform), sent once per chapter load
  (a `static_revision` counter tells the platform when to rebuild).
- `dynamic_instances`: stable id, asset id, transform, visibility, emissive scale, optional glass
  `tint` — props that move.
- `puppets`: for each puppet, a list of part instances (asset id + transform, optional `tint`).
- `lights`: local lights (stable id, kind, position, direction, colour, intensity cd, radius,
  cone angles, shadow flag).
- `sky`: the complete lighting state — sun/moon direction, colour, illuminance; sky tint;
  sky-light intensity; fog density / height falloff / colour / volumetric params; cloud coverage;
  star and aurora visibility; wind vector; exposure bias; colour grade (temperature, tint,
  saturation, contrast, gain, shadow/highlight tints); bloom; vignette; film grain.
- `camera`: position, look-at target, vertical FOV, focus distance, aperture (f-stop),
  sensor width; letterbox amount.
- `particles`: emitter states (kind, volume box, density, colour, wind response) *and* a
  small CPU particle list for the fallback renderer.
- `beams`: light-beam segments (start, end, width, colour, intensity) for mirror puzzles etc.
- `hour_pools` and `motes`: the hour-light of the signature mechanic (each lit flame's pool:
  centre, reach, hour, band, tint, strength; the dust motes in it). Pool lights and pool voices
  travel as ordinary `lights` (at most three shadowed) and audio loops. Contract:
  `docs/design/CORE_DELTA.md` §3.
- `ui`: a **draw list** in a virtual 1920×1080 canvas: rects, rounded rects, lines, arcs,
  images (by id), text runs (string UTF-8, font id, size, colour, alignment, letter spacing).
  All layout, animation and localisation are done in the core.
- `debug`: optional text lines for the overlay.

Subsystems (suggested files, the core architect finalises): `st_base` (math, strings, rng,
log), `st_json`, `st_curve` (easing, tracks, gradients, polylines), `st_data` (catalogues,
chapter, rig, clips, loc), `st_sky`, `st_anim` (puppets), `st_rules` (variables, conditions,
actions, tweens, puzzle evaluators: shadow, beam, sequence, gears, flow, weight), `st_world`
(rail player, companion, actors, props, camera director, cutscenes, audio director), `st_ui`,
`st_save`, `st_game` (facade).

### 4.3 Native harness (`/native/`)
- `make test` builds and runs all unit tests under both compilers and both standards.
- `st_sim` CLI: load a chapter, feed a scripted input/solution file, assert goals, and dump
  `FrameView` JSON at requested times (consumed by Blender previz and the UI rasteriser).
- Every chapter ships a **solution script**; CI-style check: every chapter is completable, and
  a random-input soak (fuzz) never crashes, never NaNs, never soft-locks (goal still reachable).
- AddressSanitizer + UBSan builds are part of `make test`.

---

## 5. Data formats

The core architect writes the exact schemas in `docs/DATA_FORMATS.md` together with JSON Schema
files in `pipeline/schemas/` and a validator CLI. Principles:

- JSON, UTF-8, no comments, no trailing commas, numbers with `.` decimal point.
- Ids are lowercase ASCII `[a-z0-9_]`. Asset ids are globally unique, prefixed by set
  (`kap_fairy_chimney_a`, `cmn_crate`, `chr_lale_head`).
- A **chapter file** holds: meta (title loc keys, numeral, hour), time arc and sky/mood
  keyframes, the rail graph (nodes, segments with height profile and depth curve, branches,
  rides), static placements (compact arrays for scatters), dynamic props, lights, puppets/actors
  with schedules, items, interactables, zones, **rules** (the puzzle logic), camera zones,
  audio (music, ambience layers with hour/zone conditions, positional emitters), particles,
  texts, the postcard shot, and the solution script reference.
- **Rules** are data: named variables; conditions (variables, hour ranges, positions, held
  item, companion location); actions (set variable, tween prop, move actor, give/take item, play
  sound, show bubble/title, camera shot, lock/unlock rail segment, start ride, complete chapter).
  Puzzle evaluators (shadow, beam, sequence, gears, flow, weight) expose their state as variables.
  The format must be small enough to document on two pages and strict enough to validate.
- Everything the player can softlock on must be detectable by the validator or the soak test.
- **Hour-light** (`docs/design/MECHANIC.md`, data in `docs/design/CORE_DELTA.md` §1): flames are
  data (`flame` blocks on props and items) and store an hour; objects opt in with `of_place` and
  read their *local* hour (`by: "here"`, `clock: "here"`, `local_hour()`/`hour_at()` in
  conditions); counters can run on forward sky time only (`per: "sky_forward"`). No chapter code:
  every hour rule is generic and its kindness is checked by the validator (CORE_DELTA §5).

---

## 6. Assets

### 6.1 Mesh assets (`Sunturn/SourceAssets/meshes/<set>/<assetId>.glb`)
- **One mesh object per file**, named exactly `<assetId>`. Transforms applied, no hierarchy,
  no cameras/lights/animations/skins in the file. Blender glTF exporter, `GLB`, `+Y up`,
  **no vertex colours exported** (`export_vertex_color='NONE'`), no Draco, normals exported.
- 1–3 materials per asset, named from this vocabulary (the name selects runtime behaviour):
  `opaque` (default) · `foliage` (double-sided, alpha-masked, may sway) · `emit_<tag>`
  (emissive that the game dims/brightens: `emit_window`, `emit_lamp`, `emit_fire`, …) ·
  `glass` · `water` · `glow` (unlit soft sprite).
  A slot name may carry one `_<tag>` suffix to tell apart several slots of the same behaviour
  (`opaque_metal`, `foliage_vine`): the word before the first underscore selects the behaviour.
  Two slots of one asset never share a name (importers may merge same-named materials).
  Material definition uses plain glTF PBR so Epic's importer builds stock materials:
  base-colour texture (sRGB JPEG, typically 512², max 1024²) and/or factors; roughness and
  metallic as **factors** unless a texture is really needed; emissive factor/texture with
  `KHR_materials_emissive_strength`; `alphaMode MASK` + `doubleSided` for foliage.
- Budgets (triangles): hero prop ≤ 15k · building ≤ 20k · medium prop ≤ 4k · small prop ≤ 1.2k ·
  tree ≤ 7k · grass/flower tuft ≤ 120 · far-layer silhouette ≤ 800. File size typically < 400 KB.
- **Sidecar** `<assetId>.asset.json` next to the generator output: bounds (S-space, metres),
  category, tags, triangle count, material slots, default layer, optional `sockets`
  (named local transforms: `light` with colour/cd/radius, `hang`, `sit`, `emit`, `interact`),
  `sway` (none / canopy / tuft / cloth), and a preview image path.
- Each generator renders a preview JPG (512², neutral three-point studio rig from cozykit) to
  `previews/assets/<set>/<assetId>.jpg`. Contact sheets are built per set.
- Assets are produced only through `pipeline/cozykit` export so every file passes the validator
  (naming, single mesh, bounds sanity, front direction marker, triangle budget, texture sizes,
  no vertex colours, materials vocabulary).

### 6.2 Puppets (characters, animals, NPCs)
- A puppet is a **rigid-part figure**: a skeleton of joints (name, parent, rest transform) and
  mesh parts attached to joints. No skinning. Joints overlap as ball joints by design.
- `rigs/<id>.json`: joints, part → asset id mapping, proportions, attachment sockets (hand,
  back, head-top), spring chains (braid, poncho hem, tail, lantern) with stiffness/damping.
- `clips/<id>.json`: named clips; per joint rotation (quaternion) and optional translation
  tracks sampled at 30 fps; loop flag; events (footstep, bell). Authored as real Blender
  keyframes in `pipeline/` and baked by cozykit.
- The core samples, cross-fades and layers clips, adds procedural look-at, breathing, lean and
  springs, optionally quantises time to 12 fps ("on twos") for the stop-motion feel, and emits
  one transform per part.

### 6.3 Audio (`Sunturn/SourceAssets/audio/...`, catalogue `Content/Sunturn/Data/audio.json`)
- Long loops (music, ambience): OGG Vorbis q6, 44.1 kHz stereo. Short sounds: WAV 16-bit 44.1 kHz.
- Loudness: music −18 LUFS, ambience −24 LUFS, SFX peak-normalised to −3 dBFS then per-sound gain
  in the catalogue. Loops must be seamless (cross-faded tails, verified numerically).
- Catalogue entry: id, file, category, loop, base gain, pitch variance, 3D flag and radius.

### 6.4 Fonts
- OFL fonts with full Turkish coverage, as TTF in `Content/Sunturn/Data/fonts/`, plus the licence
  texts. Font ids used by the UI draw list: `title`, `ui`, `hand`.

---

## 7. Lighting model (shared by the core, the previz and Unreal)

A deliberately simple, self-consistent scale:
- Sun illuminance at stylised noon: **10 lux**; golden hour ≈ 4; blue hour sun 0, moon ≈ 0.15–0.3.
- Local lights in **candela**. A lantern is 8–30 cd (≈ 2–7 lux at 2 m): invisible at noon,
  dominant at night. Windows/embers as emissive **nits**: 4–25.
- Exposure: auto-exposure with a narrow clamp plus a per-mood bias from the core. The picture
  must never be black or blown out if absolute scales are off by 4× — relative values matter.
- The sun travels a tilted arc chosen per chapter so shadows read well in side view (they fall
  along the path and slightly toward the camera). The core computes directions; shadow and beam
  puzzles use the same vectors analytically.
- Mood keyframes per chapter drive every field of `FrameView.sky`. Interpolation is smooth
  (monotone cubic) — turning time must never pop.

---

## 8. Camera (defaults; chapters override per zone)

Perspective, vertical FOV 24.7°, 16 m from the play plane, 2.6 m high, looking at a point 1.6 m
above the path ⇒ about 12.5 × 7 m visible at the path. Lale is ≈ 18 % of the frame height.
Critically damped follow, look-ahead in the walking direction, zone overrides (distance, height,
FOV, offsets), authored shots for set pieces. Depth of field: focus on the play plane, physically
based with a large virtual sensor so the foreground layer is clearly soft (miniature feel).
The previz uses the same numbers.

---

## 9. Unreal shell (`Sunturn/Source/Sunturn/Shell/`)

### 9.1 Principles
- **Thin and boring.** No gameplay decisions. If you are writing an `if` about the game's
  rules in the shell, it belongs in the core.
- **Conservative API only**: long-stable, widely used engine API. No experimental plugins, no
  Niagara, no UMG assets, no Blueprints, no Enhanced Input assets, no World Partition, no
  Landscape, no Chaos. The only binary assets are the ones the import script creates.
- **No assumptions about asset names**: assets are found through the generated manifest
  (`Content/Sunturn/Data/gen_manifest.json`, written by the import script) with a path-convention
  fallback, then a visible placeholder.
- Build settings: one runtime module `Sunturn`; `bUseUnity = false`; `PCHUsage = NoPCHs`
  (every .cpp includes exactly what it uses); C++20; `BuildSettingsVersion.Latest`,
  `EngineIncludeOrderVersion.Latest`.
- Every engine class/property/function used must be listed in `docs/UE_API_FACTS.md`
  (verified against Epic's Python API reference, which mirrors reflected names). If it is not
  there, verify it or do not use it.
- Unreal strings ↔ core strings are UTF-8 (`UTF8_TO_TCHAR`, `TCHAR_TO_UTF8`).

### 9.2 Classes (suggested)
- `ASunturnGameMode` — sets controller/HUD classes, spawns the director.
- `ASunturnDirector` (Actor) — owns `st::Game`; per tick: poll input → `update` → apply
  `FrameView`: scenery (instanced static meshes per asset), dynamic props, puppets, local lights,
  sky rig (directional light ×2, sky atmosphere, sky light with real-time capture, exponential
  height fog with volumetric fog, optional volumetric cloud, unbound post-process), camera,
  beams, particles (instanced-mesh fallback), audio (music/ambience components with cross-fades,
  one-shots). Holds every loaded UObject in `UPROPERTY` containers.
- `ASunturnHUD` (AHUD) — draws the core's UI draw list with Canvas; fonts from TTF files via
  Slate font info; images from the manifest.
- `ASunturnPlayerController` — key/gamepad **polling** (`IsInputKeyDown`,
  `WasInputKeyJustPressed`, `GetInputAnalogKeyState`); no input assets, no ini mappings.
- Game default map and editor startup map: `/Engine/Maps/Entry`. Everything is spawned at runtime.

### 9.3 Boot and failure behaviour
1. Locate data dir; if missing → big on-screen message (TR + EN) and stop.
2. Read manifest; if the import has not run → message explaining to wait for the Python setup
   (and where its log is), still boot with placeholders.
3. Load chapter from the save, or the prologue. Command line `-SunturnChapter=<id>`,
   `-SunturnSafe` (disable all enhancement layers), `-SunturnHour=<h>`.
4. F1 overlay: fps, chapter, hour, counts of loaded/missing assets, last log lines.
   F2 cycles quality (scalability 1–4, Lumen on/off). F5 hot-reloads data. F9 writes
   `Saved/SunturnDiagnostics.txt` (engine version, RHI, manifest summary, missing assets,
   material parameter names found, lighting state) for bug reports.
5. Chapter `calibration` shows the test pattern asset set.

### 9.4 Editor-time setup (`Sunturn/Content/Python/`)
- `init_unreal.py` schedules the setup after the editor has finished loading (tick callback,
  small batches, slow-task progress). It must never throw at import time and never block startup
  for more than a moment.
- Steps: hash `SourceAssets/**` → import new/changed glb (one destination folder per asset:
  `/Game/Sunturn/Gen/Meshes/<assetId>/`) and audio (`/Game/Sunturn/Gen/Audio/`) with automated
  import tasks → **discover** what was created via the asset registry → write `gen_manifest.json`
  (asset id → static-mesh object path, material slot names, bounds; audio id → sound path)
  → build the optional enhancement materials → write `Saved/Logs/SunturnSetup.log`.
- Defensive style: every engine call wrapped; multiple strategies where the API differs between
  engine versions; verify by reading back; never assume a name.
- **Enhancement layer** (optional, must fail soft): wind sway material for `foliage`, water,
  sky dome with stars, soft additive glow, GPU particle sprites, painterly post-process
  (Kuwahara + grade). Built with `MaterialEditingLibrary` and Custom HLSL nodes. The shell asks
  the manifest which enhancements exist and compiled, and otherwise uses the stock materials.
- The Python package must be importable outside Unreal against a fake `unreal` module so its
  logic can be exercised here (`pipeline/tests/`).

### 9.5 Config
`DefaultEngine.ini`: Lumen GI + reflections, virtual shadow maps, mesh distance fields on,
extended luminance range, static lighting off (`r.AllowStaticLighting=False`), default RHI
DX12, game mode class, maps. `DefaultGame.ini`: project name, stage `Content/Sunturn/Data`
as non-UFS files for packaging. `.uproject`: plugins PythonScriptPlugin, EditorScriptingUtilities
(and Interchange defaults); nothing experimental.

### 9.6 Decisions from the first verification pass (binding)
Made by the director after the stub-header mock compile, the three adversarial reviews and the
fix pass (reports: `docs/handoff/reports/verify__*.md`, status: `docs/SHELL_PROBE_STATUS.md`).

- **Engine and toolchain.** The owner builds with the launcher-installed Unreal Engine **5.8.x**
  and Visual Studio 2022 17.14 (MSVC 14.44). `EngineAssociation` is `"5.8"`. Code stays valid for
  5.5–5.7 where that costs nothing; 5.8 wins every conflict.
- **JSON in the shell.** The shell reads `probe.json` and `gen_manifest.json` with the core's own
  parser (`Core/st_json.h`, `Core/st_str.h`); Unreal's Json module is not a dependency. The shell
  therefore already links against the core's foundations: `Core/` can never be moved out of the
  module as an emergency measure.
- **Engine API that cannot be verified.** Where the shell wants an engine API whose existence or
  access level could not be verified, it detects it with a C++20 `requires` check in a
  template-dependent context and carries a fallback branch that uses only VERIFIED / KNOWN API.
  Both branches must compile in the mock compile. No "edit the code if it does not build" notes.
- **Debug keys.** The engine's `DebugExecBindings` are cleared in `Config/DefaultInput.ini` (only
  F3 = "viewmode lit" is kept as an escape key), so F1 / F2 / F5 / F9 belong to the shell. F9
  writes the diagnostics report and takes the screenshot itself.
- **Mock compile is a gate.** `native/mock_compile.sh` (stub headers generated from
  `docs/ue_api_facts.json` by `native/ue_stubs/gen_stubs.py`, a UHT-ish lint, a name-collision
  check against inherited engine members and a mutation self-test) must pass before any shell
  change is handed to the owner. Zero-warning policy: an explicit cast at every narrowing site.
- **Real-compiler feedback.** The owner's PC can host a helper Claude session through Remote
  Control (HANDOFF §2). Engine facts learned there from the real headers are folded back into
  `docs/UE_API_FACTS.md`, `docs/ue_api_facts.json` and the stub generator by the main session, so
  the Linux gate keeps matching the real engine.

---

## 10. Verification strategy (what "done" means)

| Layer | Verified here by |
|---|---|
| Core logic | unit tests, sanitizers, 4 compiler/standard combinations |
| Chapters | schema validator; solution-script playthrough in `st_sim`; fuzz soak |
| Hour-light rules | validator V1–V18 incl. the per-puzzle flame-graph search; `.sol` and `_alt.sol`; save/load determinism (`docs/design/CORE_DELTA.md` §5) |
| Hour-light readability | the stranger test on hand-placed Blender and Unreal frames before any chapter is data (`docs/design/CORE_DELTA.md` §6) |
| Look of assets | cozykit preview renders (agents must *look* at them and iterate) |
| Look of scenes | Blender previz of the chapter JSON through the game camera at several hours |
| Animation | rendered frame strips of clips; sim frame dumps rendered in Blender |
| UI | draw list rasterised with PIL to PNG and inspected |
| Audio | duration, loudness, clipping, silence, loop-seam checks |
| Unreal shell | syntax-level mock compile against stub headers; cross-check with `UE_API_FACTS.md`; adversarial review; Python dry-run against a fake `unreal` module |
| Unreal for real | the owner's PC — calibration chapter + diagnostics report |

Looking is mandatory: an asset or scene nobody looked at is not done. Use the Read tool on the
rendered PNG/JPG, criticise it against `docs/ART_DIRECTION.md`, and iterate.

---

## 11. Working agreements for agents

- Read `docs/GAME_BIBLE.md`, `docs/ART_DIRECTION.md` and this file first. Then read the code
  and docs of whatever you depend on. Do not guess a contract — open the file.
- Write only inside the directories your task names. No state-changing git commands.
- Leave the tree working: if you add a test it passes; if you change a schema you update the
  validator, the docs, and every existing data file.
- Report honestly. Say exactly what you ran and what you did not verify. A confident wrong
  claim about Unreal is the most expensive thing you can produce.
- Never fabricate results, renders or measurements.
