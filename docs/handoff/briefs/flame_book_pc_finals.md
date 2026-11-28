# PC brief: the flame book's final sheets on the graphics card (alev kitabı · son sayfalar)

**For the helper agent on the owner's PC.** Self-contained. Nothing here touches Unreal or the project's source:
it renders pictures with Blender's Python module (bpy 5.3.0) on the RTX 3090, exactly as the render-farm round
of 2026-11-27 set up (`docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`).

## Why
The flame book (`docs/design/FLAME_BOOK.md`) was developed on a shared Linux machine with no graphics card, at low
samples and small sizes. The director signs one picture per flame type from the close-up sheet, and the blind
viewers judge 1080p game-camera crops. Both need clean, high-sample renders. The scripts already pick the GPU
when `SUNTURN_RENDER_DEVICE=GPU`; `SUNTURN_RENDER_QUALITY` multiplies every sample count.

## Before you start
1. Pull the branch the director names and check these files exist:
   `pipeline/previz/flame/{flame_model.py, flame_rig.py, flame_grade.py, lookdev.py, kf1_flames.py, exr.py}`,
   `pipeline/previz/flame/kf1_copy/{build_kf1.py, post.py, exr.py, scene.json, sky_kf1.json}`, and the meshes in
   `Sunturn/SourceAssets/meshes/{sat,cmn,chr}/` (`.glb`).
2. The render venv from the farm round: `C:\Sunturn\.render-venv\Scripts\python.exe` (bpy 5.3.0, numpy, pillow,
   scipy). If it is missing, follow §1 of that report (project-local, no system change).
3. In `cmd`, from `C:\Sunturn`:
   ```bat
   set SUNTURN_RENDER_DEVICE=GPU
   set SUNTURN_RENDER_QUALITY=8
   set SUNTURN_FLAME_TMP=C:\Sunturn\.render-scratch\flame
   set PY=C:\Sunturn\.render-venv\Scripts\python.exe
   set OUT=C:\Sunturn\docs\handoff\pc_runs\%DATE_TAG%\flame_book
   ```
   Set `DATE_TAG` first to today's date as `YYYY-MM-DD` (for example `set DATE_TAG=2026-11-29`). Everything is
   written straight into the return folder; nothing else is written outside `%SUNTURN_FLAME_TMP%`.

## Run (one at a time; each line must end with `wrote ...`; `blind_sheets.py` writes four `wrote` lines)
```bat
%PY% pipeline\previz\flame\lookdev.py closeup --out %OUT%\closeup_sheet_hq.jpg --cell 450 600 --samples 48
%PY% pipeline\previz\flame\lookdev.py sixpx night --set a --out %OUT%\sixpx --samples 48
%PY% pipeline\previz\flame\lookdev.py sixpx day   --set a --out %OUT%\sixpx --samples 48
%PY% pipeline\previz\flame\lookdev.py sixpx night --set b --out %OUT%\sixpx --samples 48
%PY% pipeline\previz\flame\lookdev.py sixpx day   --set b --out %OUT%\sixpx --samples 48
%PY% pipeline\previz\flame\blind_sheets.py --src %OUT%\sixpx --out %OUT%\blind
%PY% pipeline\previz\flame\kf1_flames.py --out %OUT%\kf1_after_A_hq.jpg --res 1920 1080 --samples 64
%PY% pipeline\previz\flame\kf1_flames.py --out %OUT%\kf1_after_A_extras_hq.jpg --res 1920 1080 --samples 64 --extras
%PY% pipeline\previz\flame\kf1_flames.py --out %OUT%\kf1_lantern_detail_hq.jpg --res 5760 3240 --samples 48 --crop 0.38 0.40 0.52 0.62
```
Each `kf1_flames.py` run must print `kf1 copy: removed KF1 flame lights ['lantern.001', 'lokum_candle']`; copy
that line into the report (if the list is empty or different, stop: KF1's own hard light would be doubled under the
flame book's light).
The strips are optional on the PC (they were measured on Linux); if time allows, for the kindle strip:
`%PY% pipeline\previz\flame\lookdev.py strip kindle --out %OUT%\strips --res 480 640 --samples 24`.

## What must come back (to `docs/handoff/pc_runs/<date>/flame_book/`)
- every picture above (the `sixpx_*_key.json` files too), the four `blind\sheet_{night,day}_{a,b}.png` and
  `blind\KEY_not_for_viewers.json` (the key: do not open it in front of anyone, do not describe it), and
  `closeup_sheet_hq_measures.json`;
- `REPORT.md`: for each command, the seconds it took, the device Blender used (OptiX / CUDA / CPU), any warning or
  error verbatim, and **what you see** in each picture in two lines (open each one; do not describe a picture you
  did not open);
- if a command fails: the full traceback, and stop there (do not patch the scripts on the PC).

## Do not
- edit any file under `pipeline/` or `docs/` on the PC, run git commands that change state, or install anything
  system-wide;
- render two of these at once.
