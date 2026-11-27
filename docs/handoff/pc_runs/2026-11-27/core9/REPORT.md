# PC round 10: MSVC builds the whole core after the review fixes

Brief: `docs/handoff/briefs/core_pc_round9.md`. PC: Windows 11, UE 5.8.4, MSVC 14.44.

**Türkçe özet:** Çekirdeğin tamamı MSVC ile **0 hata, 0 uyarı** derlendi; hem normal derleme hem de modülün
sıfırdan yeniden derlenmesi temiz. Maket kendi kendine oynadı: **RESULT OK**, 10 işaretin hepsi aynı.
Hiçbir dosyada değişiklik yapılmadı.

## 1. The commit built

- **`e4f322c`** (`git rev-parse --short HEAD` after the pull). It contains the Linux snapshots `b599aa7`,
  `d65bda0` and `5839deb`, and my round-9 shell commit on top.
- `git status --porcelain -- Sunturn/Source` printed **nothing**: the core and shell in the tree are exactly
  the commit.

## 2. Build result: 0 errors, 0 warnings

| build | result | time | what was compiled |
|---|---|---|---|
| `Sunturn\Derle.bat` (incremental, as the brief says) | **Result: Succeeded, 0 errors, 0 warnings** | 51 s | 49 files: every core file that changed since my last build, the `Shell/Demo` files and the shell |
| `Build.bat SunturnEditor Win64 Development -Project=… -WaitMutex -Rebuild` (the same command plus `-Rebuild`) | **Result: Succeeded, 0 errors, 0 warnings** | 65 s | the whole module: **all 37 core `.cpp` files**, the 5 `st_*` files of `Shell/Demo` and the shell |

- **Why the rebuild:** the incremental build left out 11 unchanged core files (`st_coords`, `st_curve`,
  `st_expr`, `st_json`, `st_loc`, `st_log`, `st_math`, `st_mood`, `st_rail`, `st_rng`, `st_str`). The
  rebuild compiles everything in one MSVC run, so the statement covers the whole core.
- **The new pieces the brief names all compiled without a diagnostic:**
  - `st_validate_refs.cpp`;
  - `GuardedBody` in `st_player.*`;
  - `PlatformHooks::has_image`;
  - `std::size` in `st_chapter_load.cpp`;
  - the `initializer_list` in `st_game.cpp`;
  - the integrator's `vector<vector<BindState>>`;
  - the feel lab's `st_body.*` and `st_feel.*`.
- **Search of both logs:** neither contains a line with `error` or `warning`.
- **Logs:** `SunturnBuild.log` (Derle.bat) and `SunturnBuild_rebuild.log` (the rebuild), user path replaced.

## 3. The compiler switches UBT gives the core

From `Intermediate/Build/Win64/x64/UnrealEditor/Development/Sunturn/st_world.cpp.obj.rsp`, which includes
`@…/Sunturn.Shared.rsp`; the switches are the same for every core object.

| switch | value |
|---|---|
| floating point | **`/fp:precise`** |
| `/arch:` | **no /arch: switch** (the x64 default, SSE2) |
| warning level | **`/W4`**; turned off: `/wd4100 /wd4244 /wd4267 /wd4819 /wd4838` (shared) and `/wd5054` (per file); made errors: `/we4456 /we4458 /we4459 /we4668 /we4702` |
| standard | **`/std:c++20`** (per file), `/permissive-` |
| `/Zc:` | `/Zc:__cplusplus /Zc:inline /Zc:preprocessor /Zc:strictStrings-` |
| other | `/GR-` (no RTTI, per file), `/EHsc` (exceptions enabled by the shared file; the core uses none), `/Ox /Ob2 /Oi /Ot /GF /Gw /Gy /bigobj /utf-8 /d2ExtendedWarningInfo`, `/TP` |

- **Worth knowing:** `/wd4244` and `/wd4267` (conversions that may lose data, `size_t` → `int`) are off for
  the whole module. MSVC therefore says nothing about narrowing conversions that gcc or clang with
  `-Wconversion` would report.
- **Unity:**
  - `Sunturn.Build.cs:22` still has **`bUseUnity = false;`**, with `PCHUsage = PCHUsageMode.NoPCHs` (`:18`)
    and `CppStandard = CppStandardVersion.Cpp20` (`:25`).
  - The build log has no unity blob; every `.cpp` compiles on its own.
- **`BuildConfiguration.xml` on this PC:**
  - `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` exists but is **empty**
    (`<Configuration …></Configuration>`: no unity setting).
  - The Documents copy (`%USERPROFILE%\OneDrive\Belgeler\Unreal Engine\UnrealBuildTool\`) and the engine's
    `Engine\Saved\UnrealBuildTool\` copy: **not present**.

## 4. Run (a) of round 8: RESULT OK

`UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log -SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt`,
with the record `probe_demo_replay.txt` (2339 updates, 10 marks, 71 events; the same record as round 8).

```
LogSunturn: replay mark sec0_start digest fc8e3c3ac0a577e1 expected fc8e3c3ac0a577e1 OK (after 0 updates)
LogSunturn: replay mark street0_start digest fc8e3c3ac0a577e1 expected fc8e3c3ac0a577e1 OK (after 0 updates)
LogSunturn: replay mark sec1_kindle_lokum digest fc8e3c3ac0a577e1 expected fc8e3c3ac0a577e1 OK (after 0 updates)
LogSunturn: replay mark street1_lokum_settled digest 21bc6982d28ef58b expected 21bc6982d28ef58b OK (after 486 updates)
LogSunturn: replay mark sec2_turn_the_sky digest 21bc6982d28ef58b expected 21bc6982d28ef58b OK (after 486 updates)
LogSunturn: replay mark street2_sky_at_0700 digest 9b079b1f1b529fd3 expected 9b079b1f1b529fd3 OK (after 957 updates)
LogSunturn: replay mark sec3_carry_the_fire digest 9b079b1f1b529fd3 expected 9b079b1f1b529fd3 OK (after 957 updates)
LogSunturn: replay mark street3_lamp3_keeps_1845 digest 1eb47a5aebed42df expected 1eb47a5aebed42df OK (after 1619 updates)
LogSunturn: replay mark sec4_a_third_hour digest 1eb47a5aebed42df expected 1eb47a5aebed42df OK (after 1619 updates)
LogSunturn: replay mark street4_three_hours digest a94078ac4b25c0dc expected a94078ac4b25c0dc OK (after 2339 updates)
LogSunturn: replay marks: 10 OK, 0 MISMATCH; event mismatches: 0
LogSunturn: replay finished: 2339 updates, 10 marks, events 71/71 matched, digest a94078ac4b25c0dc expected a94078ac4b25c0dc RESULT OK
LogSunturn: replay: 2339 updates in 27.0 s of real time (87 per second, the still pictures included)
```

- **Result:** exit code **0**, 59 s. The lines are in `replay_a_log.txt`.
- **Picture:** `a_09_three_hours.jpg` (1920×1080, q90) looks like round 8's: 12:00, Lokum's rose glass and
  motes at cottage 1, the closing line, all four guide items ticked.
- **One visible difference:** the prompt panel is now wide enough for the three prompts, so the overflow I
  reported in round 8 has been fixed upstream.

## 5. Changes made

**None.** No file under `Sunturn/Source` (core or shell) or anywhere else was edited for this round. The
commit holds only this report folder and the round's line in `../REPORT.md`.
