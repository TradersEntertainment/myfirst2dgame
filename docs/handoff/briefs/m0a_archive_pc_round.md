# PC round M0a: the archive copy, the toolchain report, two licence PDFs (no build)

For the helper session on the owner's PC (Windows 11, UE 5.8.4 at `D:\Epic Games\UE_5.8`, repo at `C:\Sunturn`). Written
2026-11-28 by the technical director, package m0-ship-proof (`docs/handoff/briefs/quality/m0-ship-proof.md`). Split out of
`m0_pc_round.md` so it can be sent at once: **it builds nothing, cooks nothing and compiles nothing**, so it does not wait for
the Linux gate (`docs/handoff/pc_queue.md` rule 3 exempts it).

**Sahip için (Türkçe, 2 satır):** Yardımcı, yalnızca bu bilgisayarda duran 12 ücretli 3B dosyayı OneDrive'a kopyalayacak
(indirme bağlantıları **28 Kasım akşamı ~23:30'da, Türkiye saatiyle** sona eriyor) ve iki lisans sayfasını PDF olarak
saklayacak. Derleme yok, sizden bir şey istenmiyor (OneDrive açık değilse tek satır).

**Deadline:** the Tripo download links of the files in §0 expire on **2026-11-28 around 20:24–20:30 UTC** (23:24–23:30
Türkiye). Do §0 first.

## What may change in this round

- **You may not**: pull-and-build, run the editor, change any file in the repository except the new report folder, commit
  `_big/` or any `.glb`.
- **Commit and push** to the session branch: `docs/handoff/pc_runs/<date>/m0a/REPORT.md`, `toolchain_reported.json` (path in
  §1) and the saved PDFs (§2). Pull first (fast-forward only); if the pull is not a
  fast-forward, stop and report.

## 0. First: copy the paid generations that exist only here (5 minutes)

`pipeline/_explore/lale_round1/_big/` (git-ignored) holds **12 Tripo files that exist on no other machine**: the model and
rigged GLBs of Lale candidates a, c, d, e, g and two pole-head tests (`docs/legal/GENERATIONS.md` §2). Their Tripo
download links expire on **2026-11-28 around 20:30 UTC**.

1. Copy the whole folder `C:\Sunturn\pipeline\_explore\` (≈ 400 MB with `_big/`) to the owner's OneDrive:
   `%OneDrive%\Gundondu_Arsiv\2026-11-27\_explore\` (OneDrive is the durable copy chosen as option A in GENERATIONS.md §5;
   if `%OneDrive%` is empty or not syncing, copy to `D:\Gundondu_Arsiv\2026-11-27\` and say so).
2. Report: the number of files and bytes copied (`robocopy` summary), and `dir /s` of the `_big` copy (12 files expected:
   `lale_r1_{a,c,d,e,g}_{model,rigged}.glb`, `pole_head_b_kandil_model.glb`, `pole_full_test_model.glb`).
3. Do not move or delete anything in the repository.

## 1. Toolchain report (5 minutes) → `toolchain_reported.json`

Write `docs/handoff/pc_runs/<date>/m0a/toolchain_reported.json` (date = the day you run, `YYYY-MM-DD`) with exactly these
keys (values as strings; every key must be present — the Linux check counts a missing key as a mismatch; the
UBT line is in the newest `SunturnBuild*.log` under `docs\handoff\pc_runs\` or in `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`, no build
needed); the Linux gate compares them with `docs/TOOLCHAIN.md` (`python3 tools/version.py toolchain-check`):

```json
{
  "ue_version": "5.8.4",
  "ue_changelist": "<Engine\\Build\\Build.version: Changelist>",
  "ue_install_dir": "D:\\Epic Games\\UE_5.8",
  "ue_auto_update": "on|off",
  "msvc_toolset": "<the MSVC FOLDER name in parentheses on UBT's line 'Using Visual Studio 14.44.35230 toolchain (...\\MSVC\\14.44.xxxxx)': the 14.44.xxxxx after MSVC\\, not the number before 'toolchain'>",
  "visual_studio": "<VS 2022 version, e.g. 17.14.45>",
  "windows_sdk": "<the SDK on the same line, e.g. 10.0.22621.0>",
  "gpu_driver": "<NVIDIA driver version>",
  "reported_by": "PC helper, round M0a",
  "reported_at": "<UTC time>"
}
```

**Auto-update:** in the Epic Games Launcher, Library → the 5.8 engine tile → ▾ → is "Auto-Update" ticked? If the owner is
there, ask him to untick it (`docs/TOOLCHAIN.md` has his Turkish card); you may not be able to click the launcher yourself:
then report what you can read (the launcher's settings file under `%LOCALAPPDATA%\EpicGamesLauncher\Saved\Config\Windows\`)
and say "not confirmed".

## 2. Save two licences we cannot read from Linux (10 minutes)

The Linux machine gets HTTP 403 from these pages. Open each in a browser on this PC and save it as PDF (Print → Save as PDF)
into `docs/legal/terms/` with the date in the name:

| Page | Save as |
|---|---|
| `https://www.unrealengine.com/en-US/eula/unreal` (the Unreal Engine EULA; note its version/date line) | `docs/legal/terms/<date>_unreal_engine_eula.pdf` |
| the Notice of Distribution form or FAQ entry (`https://www.unrealengine.com/en-US/faq`, search "Notice of Distribution") | `docs/legal/terms/<date>_unreal_notice_of_distribution.pdf` |
| `https://www.tripo3d.ai/terms` (Tripo Terms of Service; note the date) | `docs/legal/terms/<date>_tripo_terms_of_service.pdf` |
| `https://www.tripo3d.ai/help/privacy-policy/can-i-use-models-commercially` | `docs/legal/terms/<date>_tripo_help_commercial.pdf` |

If a page needs a login or refuses, write that in the report. Do not summarise the terms yourself beyond one line each
("last updated …"): the director reads them.

## 3. Report and stop

`docs/handoff/pc_runs/<date>/m0a/REPORT.md`: §0 the robocopy summary and the `dir /s` of the `_big` copy (12 files), the
destination path; §1 the JSON as written and the source of each value (log file and line); §2 which PDFs were saved, each
with its "last updated" line, and any page that refused. **Then stop**: the packaging round is a separate brief
(`m0_pc_round.md`), sent later by the director after the Linux gate is green.
