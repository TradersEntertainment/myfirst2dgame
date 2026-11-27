# Round 6: the light maquette ("Saat Bahçesi") on the real engine

PC session, 2026-11-27, UE 5.8.4, MSVC 14.44, RTX 3090. Brief: `docs/handoff/briefs/demo1_pc_round.md`.

## Build

`Build.bat SunturnEditor Win64 Development`: **Succeeded, 0 errors, 0 warnings** (44 s). Compiled the new
`Shell/Demo/st_demo_game.cpp`, `st_demo_rules.cpp`, the shell's `SunturnProbeDemo.cpp`,
`SunturnDirectorDemo.cpp` and the architect's new `Core/st_hourlight.cpp` and changed Core headers. **MSVC had
nothing to say about any of them**, so no Core or Demo change was needed. After my two shell edits (below): Succeeded, 0 warnings.
The editor start for the setup: `instancing: 0 meshes checked, 17 skipped (marked)`, `Sunturn setup finished:
17 meshes, 239 sounds, 0 errors (0 s)`.

## What I changed (judged on the captures: "a chalk-white architect's model in which the only colour is light")

1. **HUD collision** (`Shell/SunturnProbeDemo.cpp`, prompt block): the prompt panel (y 930) overlapped the four-line
   help panel (y 924-1048) at 1920x1080, so the prompt text ran under the help text. The prompt panel moved to y 852,
   the hold bar to y 910. Commit `febbfc3`.
2. **One log line per accepted player action** (same file, after `DemoGame.update`): for every frame event of kind
   Kindled, PutOut, TaperTaken, TaperReturned, LokumStays, LokumComes, GuideDone, GuideComplete, one
   `LogSunturn: demo <t>s: <what> (flame, index, hour)`. Plus `demo <t>s: sky turn starts / stops at <h> h` when Tab+A/D,
   wheel or LB/RB begins or ends. Read-only (the game is untouched; Bloom / ThingChanged are not logged). New member
   `bDemoTurnLogged` in `SunturnProbe.h`. Commit `febbfc3`.
3. **`probe_demo.json`** (commit `3854d7c`; **the generator `native/demo/make_probe_demo.py` needs the same values**):
   - `garden.lamps.cd` 30 → **6**, `garden.lamps.post_cd` 30 → **6**. At 20:00 a door lamp sits 0.6 m from its
     facade. At 30 cd (and still at 10 cd) the facade clipped to pure white with a hard fixture shadow, once auto
     exposure had adapted to the dark frame (t0n). At 6 cd the pool is bright but holds detail.
   - `garden.lokum.cd` 12 → **8** (his pool was a hard white disc at night).
   - `texts.help[3]` (the English line) shortened: it ran off the right edge of the screen.
   Unchanged: motes (visible by day at `size_day` 0.09 / `intensity_day` 10 and not golf balls), glass and window nits,
   `camera.fstop` 8, `light.blend` 0.7, exposure offsets 0.

## The 19 pictures (`d1_<state>.jpg` with HUD, `d1_<state>_nohud.jpg` without, + diagnostics)

Every run: `-unattended`, exit 0, 46 s, 0 warnings / 0 errors in the F9 report, nothing pink, no untinted grey
shape, at most 3 local lights (start 0, t1 / t3 / t6 / foil 1, t0d / t0n / t2 2, t4 3). Glow path: the glow quads
(no sphere fallback) **are visible**, facing the camera; no pitch change was needed.

- `start` (18:45): matches in content: four gabled cottages, Lale white at the centre, Lokum white with an unlit
  brass lantern beside her, every window lit warm, cats at the bowls, smoke, moon signs, evening flowers open, the
  HUD as described. **Weakest picture:** the dusk sky tints the whole chalk model a murky mauve-grey, which reads
  as under-exposed rather than chalk-white. Not changed, because raising `glow.exposure_ev_night` would also lift
  the nights I balanced. Suggested next value: `exposure_ev_night` +0.4 together with lamps 5 cd, then re-shoot
  start, t0n and t3.
- `t0d` (12:00): noon everywhere, Lokum settled before cottage 2 with white-gold glass, cottage 3's lamp glass
  white-gold, no difference between cottages, no motes. Matches.
- `t1` (12:00): cottage 2 in its morning (window lit, glories open, frost patch, cat at the door, smoke, laundry in,
  sun sign); cottages 1 and 3 at noon (laundry out). Rose glass on Lokum, **rose motes visible by day** (soft
  points, not golf balls). Matches.
- `t2` (12:00): cottage 3's morning with a rose lamp and motes; Lokum rose beside Lale; cottage 2 at noon.
  Matches. Lokum stands partly behind the HUD dial (bottom left). The prompt still offers
  "E — Lokum'un fenerini yak" although his lantern is lit; this may be correct logic, please check.
- `t0n` (20:00): blue hour, windows lit, cats at bowls, smoke; lamps and Lokum light their surroundings in the
  blended warm-blue (the cold look is the 0.7 blend with the blue band). Matches after the candela change.
- `t3` (20:00): cottage 2 at midday inside the night (laundry out, cat stretched, window dark, evening flowers shut,
  sun sign, white-gold glass and motes); neighbours lit with moon signs; the sky stays night. Matches; the calmest
  picture.
- `t4` (20:00, wide): cottage 1 rose (morning), cottage 2 white-gold (midday), cottage 3 green (midnight: window
  dark, flowers open), cottage 4 blue hour. Four times of day in one street, clean and legible. Matches; the best
  picture of the set.
- `t6` (12:00, decoy): rose Lokum and motes at cottage 2, which shows laundry out, window lit, cat asleep, glories and
  evening flowers both open, smoke, moon sign. Matches.
- `foil` (20:00): the plain post lamp at the left end lit (cool white, quiet, no motes), cottage 1 unchanged.
  Matches.
- `d1_default_probe` (default `probe.json`, 12:30): identical to round 4 (calibration board, cubes, Lale, HUD).
- Things that remain stand-in-like: chimney smoke is three spheres per chimney (tinted light, but high and unlit,
  so they read dark against the sky); the lit windows are bright round discs behind the window cross.

Glow visibility by hour: by day the lit window and the glass of Lokum and the lamps read clearly (warm disc, rose or
white-gold point); the motes are visible as small soft points. At 20:00 the windows are strong warm discs, the
glass bright points with a halo; nothing clips except the glass centres (intended).

## What I could not verify

**The playing itself.** I cannot press keys. E (tap and hold), Q, Tab + A / D, the wheel, LB / RB, the gamepad X / Y,
the prompt changing and the flame mark on the dial during play are unverified by me. What I did verify: the states
above (each set up by `-SunturnDemoState`), the player controller binding in every run, and `Oyna.bat`. When the
owner plays, the new `LogSunturn: demo ...` lines in `Saved/Logs/Sunturn.log` show every accepted action.
- `Oyna.bat`: run once non-interactively (`cmd /c ""...\Oyna.bat" < nul"`). It found the engine at
  `D:\Epic Games\UE_5.8` and started `UnrealEditor.exe "...\Sunturn.uproject" -game -fullscreen
  -SunturnProbeFile=probe_demo`. The log showed `probe_demo.json: 150 static placements ...; light maquette
  (hour_garden), state start` and `player controller bound`. Closed after 55 s with `taskkill` (no /F).
- **Esc does not quit** (no binding in the shell or the ini); **Alt+F4** does (as `Oyna.bat` says).
- `-SunturnDemo` alone (without the probe file) was not run.

## Force feedback without an asset (the director's question)

`APlayerController::PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool
bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, EDynamicForceFeedbackAction::Type Action =
EDynamicForceFeedbackAction::Start, FDynamicForceFeedbackHandle ActionHandle = 0)`, the native overload at
`Engine/Classes/GameFramework/PlayerController.h:1315` (`ENGINE_API`). Intensity 0..1; a negative duration plays
until stopped; it returns a handle (`typedef uint64 FDynamicForceFeedbackHandle`, line 79) for `Update` / `Stop`
(`namespace EDynamicForceFeedbackAction { enum Type : int { Start, Update, Stop }; }`, line 69). **No
`UForceFeedbackEffect` asset, no module beyond `Engine`.** (A Blueprint latent variant with `FLatentActionInfo` is at
line 1291.) The lower-level `IInputInterface::SetForceFeedbackChannelValue(int32 ControllerId,
FForceFeedbackChannelType, float)` / `SetForceFeedbackChannelValues(int32, const FForceFeedbackValues&)`
(`ApplicationCore/Public/GenericPlatform/IInputInterface.h:332, 341`, pure virtual) would need `ApplicationCore`;
the controller call is the one to use. Not used in code.
