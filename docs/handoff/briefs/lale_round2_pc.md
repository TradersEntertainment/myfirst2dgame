# Brief for the PC helper: Lale, round 2: generate the two finalists eight ways, rig, export, and render every board on the GPU

From the character designer, 2026-11-28. The owner asked (translated): *"Have you prepared the visual of our main
character? I want you to go to extreme lengths over it."* Round 1 (`pipeline/_explore/lale_round1/`) gave eight
models. Strangers looked at all eight, a selection panel chose two finalists, and a critic attacked the choice.
`docs/design/character/ROUND2.md` records what was decided and why. This round generates the two finalists again
with round 1's lessons built in: 6 text prompts and 2 image routes. Every result is rigged and exported. This time
**you also render each result's board and cover on this PC's RTX 3090** (about 20 s a board, from the render-farm
report) and commit them as they are made.

## Read first
- `docs/design/character/lale_round2.json`: **the only source of prompts and settings.**
  - `finalists[0]` (Sade, from round 1's h) and `finalists[1]` (Onun paltosu, from round 1's b): each has three
    `text` entries (`id`, `prompt`, `negative_prompt`, `settings`) and one `image_route` (`steps`, `settings`).
  - `what_to_check`: the checks, the first of which is Gate 0 at intake.
  - `plan`: the call budget, the order, and `do_not`.
  - Use every prompt and negative prompt **verbatim**. Never add the game's, the owner's, the town's or the
    character's name to a prompt or a task name: generic words only.
- Your own round-1 report, `pipeline/_explore/lale_round1/REPORT.md`: same relay, same manifest layout, same
  `glb_stats.py`, same honesty.
- The render-farm report, `docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`, and `pipeline/character/README.md`
  ("Render device, quality, Windows"). Since that report, the Linux side has added the GPU switch
  (`SUNTURN_RENDER_DEVICE`), moved the fonts into the repository (`pipeline/ui/fonts/`) and made the `/tmp`
  defaults `tempfile.gettempdir()`. None of these has been run on Windows yet. You are the first.

## Credits (important)
This round spends Tripo credits:
- 6 `tripo_text_to_model` and 2 `tripo_multiview_to_model` at the HD setting with detailed texture;
- 8 `tripo_rig_model` and 16 `tripo_export_model`;
- at most 4 retries (Gate 0 only) and at most 2 `tripo_texture_model`;
- **at most 38 calls in all.**

The owner approved credit spending in your earlier sessions ("…up to 4,500 credits…" and "you have credit
approval, everything is allowed"). Round 1 used 37 calls. **If your permission system asks again or blocks a call,
do not work around it in any way.** Stop, say in your report exactly which call was blocked and what the owner has
to type, and do the parts that need no credits: the renders of whatever already exists. Never use a pasted API
key; use only the MCP's own sign-in.

## What to do
1. `git pull` the session branch. Read the JSON. If a prompt is longer than the tool accepts, apply the JSON's
   `prompt_length_note` and record it. Do not rewrite prompts in any other way.

2. **The six text entries**, in the JSON's order: `lale_r2_h1`, `h2`, `h3`, `lale_r2_b1`, `b2`, `b3`.
   a. Call `tripo_text_to_model` with the entry's `settings` (the newest HD version the server lists, texture + PBR,
      `texture_quality` detailed, delight, `quad=false`, `face_limit` 42 000) and its negative prompt.
      - If the tool offers `model_seed` / `texture_seed`, use 201, 202 and 203 for the finalist's first, second
        and third prompt. Otherwise leave them unset and record that.
      - Save the result as `pipeline/_explore/lale_round2/<id>/model.glb`, and the server preview as
        `model_preview.webp`.
   b. **Gate 0** (the first line of `what_to_check`), from the preview, with a back view if the tool gives one:
      - one adult figure;
      - a **single-breasted** coat (one row of buttons);
      - **a knot visible** at the back of the head;
      - arms down at about 35–50°.

      Round 1 failed on exactly these points, against the prompt. A double-breasted coat, or a cropped head with no
      knot, gets **one** retry with the next seed. Keep both files (`model_retry.glb`), and say which is better and
      why. **No more than four retries in the whole round**; after the fourth, keep what came back and note it.
   c. Call `tripo_rig_model` on the better file (topology `biped`, spec `unreal`) and save `rigged.glb`. Then call
      `tripo_export_model` to **FBX** (`rigged_export.fbx`) and to **GLB** with texture_size 2048
      (`rigged_export.glb`).
   d. **Render its board at once** (step 4). Commit after every two models.

3. **The two image routes** (`lale_r2_h_img`, `lale_r2_b_img`). The Linux side renders their four input pictures
   with a new studio tool (`character.mvinput`). Run a route only if, when you get to it,
   `pipeline/_explore/lale_round2/<id>/input/` holds `front.png`, `left.png`, `back.png` and `right.png`, **and**
   `input/GATE_OK.txt` exists. That file is written on Linux after three blind viewers have called the source
   figure a woman at game size.
   - If a route's pictures are not there, skip it and say so. Do not make the pictures yourself.
   - Upload the four pictures and call `tripo_multiview_to_model` with the route's `settings` (front, left, back,
     right, in that order). If the tool takes only three views, send front, left and back, and record it.
   - Then rig, export and render exactly as in step 2c–d.
   - Call `tripo_texture_model` only if the shape is right and only the colours are wrong, and at most once per
     route.

4. **The boards, on the GPU.** Run from `C:\Sunturn\pipeline`, one model at a time, in the same console session:
   ```bat
   set SUNTURN_RENDER_DEVICE=GPU
   set SUNTURN_RENDER_QUALITY=8
   set SUNTURN_CHARACTER_SCRATCH=C:\Sunturn\.render-scratch\character
   set SUNTURN_TRIPO_TOOLS=C:\Sunturn\.render-scratch\tripo-tools
   C:\Sunturn\.render-venv\Scripts\python.exe -m character.board _explore\lale_round2\lale_r2_h1 --id lale_r2_h1 ^
       --title "lale_r2_h1 — Sade, sözle" --idea "<the entry's idea, from the JSON>" ^
       --standins scarf,braid,lighter,pole
   ```
   - Take `--title` from the entry's `id` and `name_tr`, and `--idea` from its `idea` (the board's default reads
     only the round-1 JSON).
   - **Leave `--out` unset this time.** The board then writes to `previews/character/<id>/` (`board.jpg`,
     `board_1920.jpg`, `key.jpg`, `parts/`). That folder is what gets committed: the boards are this round's
     product.
   - The folder must hold `rigged.glb` or `rigged_export.glb`. If `model.glb` is over 8 MB and goes to `_big/`,
     the tool uses the rigged file for everything, as in the render-farm run.
   - **Log the first board's device line.** It must say OptiX (or CUDA) on the RTX 3090. If the log says it fell
     back to the CPU, stop rendering and report the lines. A CPU board takes about 10 minutes here, and the GPU
     path is what this brief tests.
   - **If the board fails** (a font, a path, the GPU switch), stop after the first failure. Report the traceback in
     full, as in the render-farm report, and keep generating; the Linux side will render. Do not patch the
     pipeline.
   - After all eight models, run the two comparison sheets:
     ```bat
     C:\Sunturn\.render-venv\Scripts\python.exe -m character.compare lale_r2_h1 lale_r2_h2 lale_r2_h3 lale_r2_h_img lale_r2_b1 lale_r2_b2 lale_r2_b3 lale_r2_b_img --sheet faces --out ..\previews\character\lale_r2_faces.jpg
     C:\Sunturn\.render-venv\Scripts\python.exe -m character.compare lale_r2_h1 lale_r2_h2 lale_r2_h3 lale_r2_h_img lale_r2_b1 lale_r2_b2 lale_r2_b3 lale_r2_b_img --sheet costume --out ..\previews\character\lale_r2_costume.jpg
     ```
     Leave out any id that has no board.
   - **Look at every board you make**, at least `board_1920.jpg` and `key.jpg`, and write what you see (step 5).
     Look at the night world frame at 1:1 (`parts/world_night_full.jpg`), not only at the 3× crop: would a stranger
     see a woman there?

5. Write the manifest and the report.
   - **`pipeline/_explore/lale_round2/manifest.json`**: every call (tool, parameters with the full prompt, task,
     model and export ids, server seconds, seeds if any), plus statistics from `glb_stats.py` (triangles,
     materials, textures and sizes, skin joints).
   - **`pipeline/_explore/lale_round2/REPORT.md`**, with:
     - **a Turkish first line for the owner:** how many calls to look up in Tripo Studio's history, and the time
       window;
     - **a table:** id, the idea in five words, triangles, seconds (generate / rig / FBX / GLB / board), retried or
       not, rig ok or not, board device;
     - **per model, honestly**, from the preview and the board:
       - single- or double-breasted;
       - knot or no knot, and whether the hair ends clean at the nape;
       - fingers separate or fused, on both hands;
       - hem height and whether the back vent shows;
       - whether the trouser legs exist under the coat;
       - the arm angle;
       - the face (the age it shows, the eyes' colour, the skin's colour, whether it is the same person as its
         siblings);
       - anything fused that should not be;
     - **which two you would pick and why.** Your eye counts, but the decision is made after the blind viewers.

6. **File sizes:** every file must be under 8 MB. A larger file stays out of git under
   `pipeline/_explore/lale_round2/_big/`, named `<id>_<file>`; say so in the report. Round 1's boards were about
   1 MB; at quality 8 they may be larger, so check before committing.

   Commit and push to the session branch as you go, at least after every two models: the models **and** their
   `previews/character/lale_r2_*/` folders. The Linux side starts the blind viewers as soon as boards arrive.
   - No force-push.
   - Nothing under `Sunturn/Saved`, `Binaries`, `Intermediate`, `DerivedDataCache` or `Content/Sunturn/Gen`.
   - Nothing from `.render-scratch` or `.render-venv`.

## Not in this round
- No import into the engine and no build.
- No change to any pipeline file. If a tool fails, report it; do not fix it.
- Do not render unless the owner's display GPU is free: **no Unreal session open while rendering** (render-farm
  report, "Practical limits").

## Final answer
- The report's table.
- Your two picks.
- The device line of the first board.
- Anything that was blocked or failed, with the exact text.
- The commit ids.
