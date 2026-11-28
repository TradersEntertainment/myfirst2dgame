# Brief for the PC helper: the four surreal directions at final quality on the GPU, and five sculpt-reference generations

From the character lead, 2026-11-28.

**Why.** The owner asked (translated): *"We could make Lale a bit surreal, like in the game Journey. What do you
say?"* Four designers built four directions by code on one shared frames kit. Each direction was shown to strangers
and to two critics. Everything so far is draft quality on the Linux CPU. The comparison is in
`docs/design/character/SURREAL.md`, with the owner's page in `SURREAL_TR.md`.

This round has two parts:
1. **Render every direction's frames at final quality on this PC's RTX 3090.** This needs no credits.
2. **Five generator calls.** These are sculpt references for the recommended combination: two heads, one hand in two
   states and one coat. They spend credits.

Nothing goes to the owner from this PC. The Linux side puts it on a sheet first.

## Read first
- **`docs/design/character/lale_surreal_gen.json`.** It is the only source of prompts, settings and commands.
  - `prompts`: five entries, each with `id`, `prompt` and `negative_prompt`; all of them use `settings_text`.
  - `final_frames`: the environment and the five render commands.
  - `plan`: the call budget and the order.
  - `do_not`: what you must not do.
  - Use every prompt and negative prompt **verbatim**. Never add the game's, the owner's, the town's or a character's
    name to a prompt or a task name. Generic words only.
- **`pipeline/_explore/lale_surreal/kit/README.md`**, the section "Quality, device, Windows". The kit's GPU path is
  written to the API but has **not been run on Windows**. You are the first.
- **`pipeline/_explore/lale_surreal/sheet/final_frames.py`.** This is the runner. It points each direction's own
  unchanged code at `previews/character/surreal/final/<direction>/`, so the draft frames stay as they are.
- **Your round-2 report, `pipeline/_explore/lale_round2/REPORT.md`.** Use the same honesty and the same manifest
  habits.

## Credits (important)
This round spends Tripo credits:
- 5 `tripo_text_to_model` at the HD setting with detailed texture;
- 5 `tripo_export_model` (GLB only, **no rig calls**);
- at most 2 retries;
- **at most 12 calls in all.**

The owner approved credit spending in your earlier sessions ("…up to 4,500 credits…" and "you have credit approval,
everything is allowed").

**If your permission system asks again or blocks a call, do not work around it in any way.**
- Stop the credit part.
- Say in your report exactly which call was blocked and what the owner has to type.
- Do the parts that need no credits: the final frames.

Never use a pasted API key; use only the MCP's own sign-in.

## What to do
1. `git pull` the session branch and read the JSON.

2. **Final frames first** (no credits). Run them only when no Unreal session is open on the GPU. From
   `C:\Sunturn\pipeline\_explore\lale_surreal`:
   ```bat
   set SUNTURN_RENDER_DEVICE=GPU
   set SUNTURN_CHARACTER_SCRATCH=C:\Sunturn\.render-scratch\character
   set SUNTURN_TRIPO_TOOLS=C:\Sunturn\.render-scratch\tripo-tools
   C:\Sunturn\.render-venv\Scripts\python.exe -m sheet.final_frames ters_lale --only F1
   ```
   - **Log the device line of this first frame.** It must say OptiX (or CUDA) on the RTX 3090. If it fell back to
     the CPU, stop rendering and report the lines.
   - Then run the five directions, one at a time, in this order: `ters_lale`, `serbest`, `boya`, `mermer`,
     `baseline`.

     ```bat
     C:\Sunturn\.render-venv\Scripts\python.exe -m sheet.final_frames ters_lale
     ```
     The full set of commands is in the JSON (`final_frames.commands_windows`).
   - `baseline` needs Node and the cozykit decoder (`SUNTURN_TRIPO_TOOLS`), as the studio does.
   - **If a direction fails** (a font, a path, a missing texture, the GPU switch), report the traceback in full and
     go on to the next direction. **Do not patch the pipeline.**
   - Record the seconds per frame from each `parts/frames.json`.
   - **Look at every final frame you make,** and above all F1 at 1:1, not only scaled. Write what you see: would a
     stranger see a woman there? Did the final quality change anything beyond noise?

     For Serbest, also look at `F10b_run_shadows.jpg`: is the girl with the suitcase clear on the wall?

3. **The five generator calls**, in the JSON's order: `surr_head_a`, `surr_head_b`, `surr_hand_grip`,
   `surr_hand_open`, `surr_coat`.
   1. Call `tripo_text_to_model` with `settings_text` and the entry's negative prompt.
      - Seeds 301 to 305, if the tool offers them; otherwise record that they were not set.
      - Save to `pipeline/_explore/lale_surreal/gen/<id>/model.glb`, and the server preview as
        `model_preview.webp`.
   2. **Intake check**, from the preview: the entry's line in `what_to_check`. A head that comes back
      without a mouth, with a cap or bowl cut of hair, or as a realistic stock face gets **one** retry with the
      next seed (seed + 10). Allow **at most two retries in the whole round**. Keep both files, and say which is
      better and why.
   3. Call `tripo_export_model` to GLB (texture_size 2048), saved as `export.glb`. **No rig.**
   4. Render nothing for these. The Linux side views them.

4. **Manifest and report.**
   - **`pipeline/_explore/lale_surreal/gen/manifest.json`**: every call, with the tool, the parameters including the
     full prompt, the task and model ids, the server seconds and the seeds. Add the statistics from
     `pipeline/_explore/lale_round2/glb_stats.py` (triangles, materials, textures).
   - **`pipeline/_explore/lale_surreal/gen/REPORT.md`**, with:
     - **a Turkish first line for the owner:** how many calls to look up in Tripo Studio's history, and the time
       window;
     - **the render table:** direction, frames done, seconds per frame, the device line, any failure;
     - **per final frame set, honestly:** what final quality changed and what it did not change. The critics' defects
       are not noise and will still be there: the neck, the hands, the feet, the cone coat, the egg face.
     - **per generated reference, honestly:**
       - for the heads: is there a mouth, are there lids and brows that hold shadow, how long is the neck, is the
         hair off the forehead, what age does it show;
       - for the hands: are the fingers separate, closed with weight, or splayed;
       - for the coat: is it single-breasted, does the flare come from folds or is it a cone, where is the hem, do
         the legs show;
       - what in each is usable as a sculpt reference.

5. **File sizes.** Every file must be under 8 MB.
   - A larger file stays out of git, under `pipeline/_explore/lale_surreal/gen/_big/` named `<id>_<file>`, or under
     `previews/character/surreal/final/_big/`. Say so in the report.
   - Final 1920×1080 JPEGs should be about 1 MB; check before committing.

   Commit and push to the session branch as you go: after each direction's final frames, and after the generator
   calls.
   - No force-push.
   - Nothing under `Sunturn/Saved`, `Binaries`, `Intermediate`, `DerivedDataCache` or `Content/Sunturn/Gen`.
   - Nothing from `.render-scratch` or `.render-venv`.

## Not in this round
- No Unreal import, no build, no engine test. The coat and shadow tests in `SURREAL.md` §6.3 get their own brief.
- No change to any pipeline file. If a tool fails, report it; do not fix it.
- No rig calls, and no image or multiview routes.
- Nothing shown to the owner.

## Final answer
- The render table and the first frame's device line.
- One line per generated reference: usable or not, and why.
- Anything that was blocked or failed, with the exact text.
- The commit ids.
