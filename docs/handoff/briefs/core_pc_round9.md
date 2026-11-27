# PC round 9 brief: MSVC builds the whole core after the review fixes

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44, RTX 3090). Written 2026-11-27
(night) by the core fix engineer. Background: `docs/CORE_STATUS.md` (§1a lists tonight's review fixes),
`native/INTEGRATION_NOTES.md` (last entry), round 8: `docs/handoff/pc_runs/2026-11-27/replay1/REPORT.md`.

**Turkish summary / Türkçe özet:** Bu turda yalnızca derleyip doğruluyoruz. Çekiyorsun, `Derle.bat` ile
derliyorsun; MSVC tüm çekirdek için **0 hata, 0 uyarı** demeli (varsa her birini aynen yaz). Sonra 8. turun
(a) koşusunu (maket kendi kendine oynar) tekrar çalıştırıp hâlâ `RESULT OK` olduğunu gösteriyorsun. Çekirdek
dosyalarına dokunmak yok: bir MSVC hatasında metni aynen raporla.

## 0. What this round proves (and what it does not)

The PC built `abdfe0f` with 0 errors and 0 warnings. Since then the core gained the final M3 (world
simulation, `Game`, the step order), the integrator's fixes and tonight's review fixes. **None of that has
been compiled by MSVC.** This round compiles all of it and re-runs the maquette replay to show that nothing
the shell already had broke. It does not play the core's chapters in the engine (the shell is not wired to
`st::Game` yet).

New in the core since `abdfe0f` that MSVC has never seen (for your eyes only; you change none of it):
- a new core file `Core/st_validate_refs.cpp` (the validator's rig / clip / loc-key checks);
- `Core/st_player.h/.cpp`: a new class `GuardedBody` (uses `std::unique_ptr`, `std::move`);
- `Core/st_platform.h`: `PlatformHooks` gained an optional field `has_image`
  (`std::function<bool(std::string_view)>`). The shell's code that fills `PlatformHooks` member by member
  compiles unchanged; if the shell uses brace initialisation of `PlatformHooks`, that also still compiles
  (the new member is last and defaulted);
- `std::size` with `<iterator>` in `st_chapter_load.cpp`, an `initializer_list` of `std::string*` in
  `st_game.cpp`, a `vector<vector<BindState>>` (the integrator's, also never compiled by MSVC).
- The feel lab's `Core/st_body.*` / `Core/st_feel.*` may have changed too (another team): report their
  diagnostics exactly like the rest.

## 1. Pull and build

1. Close the editor. Pull. Write down the commit id you built: `git rev-parse --short HEAD`.
2. Check that the core you pulled is complete (tonight's first MSVC error was a half-committed core):
   `git status --porcelain -- Sunturn/Source` must print nothing.
3. `Sunturn\Derle.bat`.

**Expected: 0 errors, 0 warnings for the whole project, Core included.**

- Report **every** error and **every** warning, verbatim: file, line, column, code (`C4xxx` / `C2xxx` /
  `LNKxxxx`) and text. Search the build log for `error` and `warning` and copy each matching line plus the
  two lines before it.
- **You may not edit any file under `Sunturn/Source/Sunturn/Core/`.** On an error there, stop, copy the exact
  text into the report, and do not work around it (no local checkout of an older core this time: the point of
  the round is to see what MSVC says about this one).
- A shell error (outside `Core/`) may be fixed with the smallest change that makes it compile, as in earlier
  rounds; report the diff.
- Keep the full build log as `SunturnBuild.log` in the report folder.

## 2. The floating-point model (copy two switches, change nothing)

Nobody has recorded which floating-point model UBT gives the core. Find one core object's response file
under `Sunturn\Intermediate\Build\Win64\` (search for `st_world.cpp.obj.rsp`; any `st_*.cpp.obj.rsp` will do)
and copy into the report:
- every switch that starts with `/fp:` (for example `/fp:precise`, `/fp:fast`, `/fp:strict`), or say "no
  /fp: switch";
- every switch that starts with `/arch:`, or say "no /arch: switch";
- and whether `/Zc:` switches, `/std:c++20` and `/W4` (or `/W3`) appear.
Also say whether `Sunturn.Build.cs` still has `bUseUnity = false` and whether any `BuildConfiguration.xml`
on this PC sets unity builds (`%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` and
`Documents\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml`): the core does **not** compile as a unity
blob (helper names repeat across files), so unity must stay off for this module.

## 3. Re-run the maquette replay (run (a) of round 8)

Exactly run (a) of `docs/handoff/briefs/demo1_pc_round8.md` §3:

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
  -SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt
```

It must end with the same lines as round 8: 10 marks OK with the same digests (the last one
`a94078ac4b25c0dc`), `events 71/71 matched`, `RESULT OK`. Keep the `LogSunturn: replay` and `LogSunturn: demo`
lines as `replay_a_log.txt`. Pictures: keep only `a_09_three_hours.jpg` (1920x1080, JPEG q90) and say whether
it looks like round 8's. If the record file or the digests changed upstream (another team owns the maquette),
the brief of that team wins: say which record you used.

Run (b) is not needed this round.

## 4. Report

Write `docs/handoff/pc_runs/<date>/core9/REPORT.md` with:
1. **The commit id built** (and that `git status --porcelain -- Sunturn/Source` was empty).
2. **Build result**: errors and warnings (verbatim, every one) or "0 errors, 0 warnings"; the build time.
3. **Section 2's switches** (`/fp:`, `/arch:`, `/W`, `/std:`, `/Zc:`), `bUseUnity`, and any
   `BuildConfiguration.xml` unity setting.
4. **Run (a)**: the RESULT line, the 10 digests (or the first mismatch), events matched, exit code, the picture.
5. Every change you made anywhere (diff), or "none".

Commit only the report folder, never a core file.

## 5. For whoever commits the round (Linux side, before pushing)

Run `make -C native snapshot-check` (nothing under `Sunturn/Source` or `native` left out of the commit) and
`make -C native committed` (builds, tests and solves the commit's own tree, about 100 s; it prints the /tmp
directory it used, delete it afterwards). Both were added tonight because the last three PC failures were
partial snapshots.
