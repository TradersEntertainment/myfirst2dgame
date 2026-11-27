# A render farm on the owner's PC: bpy 5.3.0 + Cycles on the RTX 3090 (report)

Brief: `docs/handoff/briefs/pc_render_farm.md`. PC: Windows 11 Pro 10.0.26300, Intel i9-11900K (8 cores /
16 threads), 64 GB RAM, NVIDIA GeForce RTX 3090 24 GB (driver 610.88, CUDA UMD 13.3, WDDM with the display on
it).

## Result

- **Set-up works project-locally:** the exact Linux versions, all inside `C:\Sunturn`, with no system-wide
  change and no permission prompt.
- **OptiX renders the proof frame (1080p, 256 samples) in 5.5 s.** CUDA takes 6.1 s and the CPU (16 threads)
  134 s, so the GPU is **about 25 times faster**. 4K at 512 samples takes 39 s on OptiX. The three devices give
  the same picture (largest pixel difference 3/255).
- **The character board (`python -m character.board`) runs on Windows up to the board itself.**
  - The Node decoder, the import, the rig front check and all 46 parts plus `parts.json` work.
  - It stops at the first text on the board: **`FileNotFoundError: LiberationSerif-Regular.ttf`**, because
    the font folders are Linux paths.
  - On this PC's CPU, with the tool's 2 threads, the renders took **603 s**.
  - The same board on OptiX, through a run-time override that changes no pipeline file, took **20 s**: about
    30 times faster, for the same picture.
- **Recommendation:** yes, this PC can render the finals, with four small changes on the Linux side
  (section 5).

## 1. Set-up (project-local; the commands for a `RenderKur.bat`)

Found on the PC:
- `py -0p` lists Python 3.13.3 (a per-user install at `%USERPROFILE%\AppData\Local\Programs\Python\Python313\`),
  plus 3.12, 3.11 and 3.9. I used the 3.13; the engine's bundled Python was not considered.
- `node --version` gives **v24.11.1** (`C:\Program Files\nodejs\`), with npm 11.6.2. The Linux side uses
  Node 22; v24 ran the decoder without complaint (step 3).
- `uv`: not installed.

Commands, from `C:\Sunturn`, in this order:

```bat
py -3.13 -m venv C:\Sunturn\.render-venv
C:\Sunturn\.render-venv\Scripts\python.exe -m pip install --upgrade pip
C:\Sunturn\.render-venv\Scripts\python.exe -m pip install bpy==5.3.0 numpy pillow scipy
npm install --prefix C:\Sunturn\.render-scratch\tripo-tools @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions meshoptimizer
```

- `.git/info/exclude` gained `.render-venv/`, `.render-scratch/` and `.render-python/`. This is local and not
  committed.
- The pip install took 72 s (the bpy wheel is downloaded once) and the npm install 7 s.
- No system-wide installer ran, PATH was not touched, and no permission prompt came up.
- A `RenderKur.bat` should check `py -3.13 --version` first. If it fails, the owner has to install Python
  3.13 from python.org; this PC already has it.

**Versions installed** (`pip list`): **bpy 5.3.0** (the exact wheel exists for Windows, build hash
`02f0899d78e3`), **numpy 2.5.5**, **pillow 13.0.0**, **scipy 1.18.1**, pip 26.3; Python 3.13.3. npm:
`@gltf-transform/core|extensions|functions` ^4.5.1, `meshoptimizer` ^1.3.0. They match the Linux side's
3.13.x / 5.3.0 / 2.5.x / 13.x / 1.18.x.

## 2. Proof: one picture and the numbers

`tools/pc_render/proof.py` builds the scene:
- a ground and three spheres of roughness 0.08 / 0.4 / 0.85 (metal, glossy, matte);
- one small warm emitter and a cool area light;
- a dim sky;
- a camera with depth of field (f/1.8) focused on the middle sphere.

Render settings: Cycles, OpenImageDenoise, **adaptive sampling off** so that every device does exactly the
same work. Before the timed render, a tiny warm-up render (64x36, 1 sample) loads the kernels; it is timed
separately. Usage is in the script's docstring.

**Device list, as Blender reports it** (`cycles` add-on preferences after `refresh_devices()`):

```
NVIDIA GeForce RTX 3090                 type CUDA   id CUDA_NVIDIA GeForce RTX 3090_0000:01:00
11th Gen Intel Core i9-11900K @ 3.50GHz type CPU    id CPU
NVIDIA GeForce RTX 3090                 type OPTIX  id CUDA_NVIDIA GeForce RTX 3090_0000:01:00_OptiX
```

Only the RTX 3090 of the chosen type was enabled for each GPU run. Blender also logs
`WARNING HIPEW initialization failed: Error opening HIP dynamic library`: that is the AMD back-end, which is
harmless here.

### Timing table

| render | device | seconds | warm-up | GPU memory (whole card, MiB): before → peak |
|---|---|---:|---:|---|
| 1920×1080, 256 spp, OIDN on GPU | **OptiX** | **5.45** | 0.57 | 2946 → 5371 |
| 1920×1080, 256 spp, OIDN on CPU | OptiX | 11.07 | 0.57 | 2882 → 4653 |
| 1920×1080, 256 spp, OIDN on GPU | CUDA | 6.08 | 0.41 | 2880 → 4634 |
| 1920×1080, 256 spp, OIDN on CPU | CPU, 16 threads | 134.27 | 0.12 | — |
| **3840×2160, 512 spp**, OIDN on GPU | **OptiX** | **39.14** | 0.54 | 2942 → 6628 |

- **"Seconds"** is `bpy.ops.render.render` around the full-size render: scene sync, path tracing, denoising
  and writing the PNG.
- **GPU memory** is polled from `nvidia-smi` every 0.25 s for the whole card. About 2.9 GB of the "before"
  figure is the Windows desktop and the open programs, so the render itself used about 1.8–3.7 GB of 24 GB.
- **Two things that matter for the pipeline's own scripts:**
  1. **`scene.cycles.denoising_use_gpu` is `False` by default** in bpy 5.3.0. A GPU render then denoises on
     the CPU, which costs 5.6 s per 1080p frame here, as much as the whole OptiX render. Set it to `True`
     with the GPU.
  2. **The very first OptiX run on this PC took 11.2 s with CPU denoising**, practically the same as the later
     warm run with CPU denoising (11.07 s). So the kernel cache cost only the warm-up: 1.9 s the first time,
     0.4–0.6 s once cached. Every new process pays that warm-up and the scene set-up, so a batch should still
     render several frames per process.
- **The pictures agree.** Compared with the OptiX frame: CUDA's mean absolute difference is 0.02/255, the
  CPU's 0.05/255, and the largest single difference is 3/255 for both. No pixel differs by more than 8/255.
  So only the OptiX pictures are kept: `proof_optix.jpg` (1080p), `proof_optix_4k_small.jpg` (the 4K frame
  scaled to 1920) and `proof_optix_4k_crop100.jpg` (a 960×540 crop at 100 %, around the warm emitter: clean
  edges, no denoiser blotches).
- The full log, with every command, warning and RESULT line, is in `proof_log.txt`.

**A Windows trap found on the way.** `scene.render.filepath` with a *relative* path (`.render-scratch\proof\…`)
was written to **`C:\.render-scratch\proof\proof_optix.png`**: Blender resolved it against the drive root,
not the working directory. The script now passes an absolute path. Any pipeline script that hands Blender a
relative output path will do the same on Windows.

## 3. One real tool: `character.board` on `lale_r1_a`

The command, from `C:\Sunturn\pipeline`:

```bat
set SUNTURN_CHARACTER_SCRATCH=C:\Sunturn\.render-scratch\character
set SUNTURN_TRIPO_TOOLS=C:\Sunturn\.render-scratch\tripo-tools
C:\Sunturn\.render-venv\Scripts\python.exe -m character.board _explore\lale_round1\lale_r1_a --id lale_r1_a_pc ^
    --rig _explore\lale_round1\lale_r1_a\rigged_export.glb --out C:\Sunturn\.render-scratch\board\lale_r1_a_pc
```

This is the brief's command plus `--out`. Without it the board would write into `previews/character/` inside
the working tree, so I pointed it at the git-ignored scratch folder. No pipeline file was changed.

**How far it got: every render, then the compositor's first line of text.**
- **Decode:** the meshopt GLB went through `node pipeline\cozykit\tools\gltf_decode.mjs` (Node v24.11.1 and
  the npm packages above) without trouble.
- **Import and front:** `figure rigged_export.glb: 39338 triangles, rig yes (80 joints), front rig (high)`.
  `lale_r1_a/model.glb` lives in `_big/` on this PC, so the tool used the rigged export as the figure.
- **Rendered, 46 parts:**
  - turnaround ×5, faces ×3, portrait, details ×4, weights ×3;
  - poses ×9 with silhouettes, the standing and tortoise silhouettes;
  - the three peers, loaded from `tripo_test2/3`;
  - the world at night, morning and noon (full and 3× crops);
  - `key.png` (1920×1080).
  - `parts.json` was written.
- **Then:**
  ```
  File "C:\Sunturn\pipeline\character\board.py", line 480, in main
    paths = compose.board(B.out, B.meta)
  File "C:\Sunturn\pipeline\character\compose.py", line 80, in board
    C.text((M, 52), title, 64, 'serif', INK)
  File "C:\Sunturn\pipeline\character\compose.py", line 35, in text
    self.d.text(xy, s, font=_f(kind, size), fill=fill, anchor=anchor)
  File "C:\Sunturn\pipeline\character\compose.py", line 22, in _f
    return ImageFont.truetype(common.font_path(kind), size)
  File "C:\Sunturn\pipeline\character\common.py", line 60, in font_path
    raise FileNotFoundError(name)
  FileNotFoundError: LiberationSerif-Regular.ttf
  ```
  So `board.jpg`, `board_1920.jpg` and `key.jpg` were not written. Per the brief I stopped at this first
  error. The log had no other error and no warning.

**The pictures are right.** `board_parts_cpu.jpg` is a contact sheet of seven parts as rendered on Windows:
three turnaround views, the candle portrait, a three-quarter face, and night and noon at the game camera.
`board_key_cpu.jpg` is the key image (kneeling by the tortoise and its lantern). Textures, lights and poses
all came through. At 28 samples the dark wall in the key image shows soft denoiser blotches, which more
samples would remove.

**Timing** (the tool's own `parts.json`, `timing_s`):

| phase | CPU, 2 threads (the tool as written) | OptiX, RTX 3090 (run-time override) |
|---|---:|---:|
| atelier (turnaround, faces, portrait, details, weights, poses, silhouettes) | 242.9 s | 10.5 s |
| peers | 4.8 s | 0.0 s |
| world (night, morning, noon, full and crops) | 184.7 s | 6.3 s |
| key (1920×1080, 28 spp) | 169.8 s | 3.4 s |
| **renders, total** | **603.1 s** (wall 604 s) | **20.2 s** (wall 22 s) |

- **On the CPU**, the whole board is about 10 minutes with the tool's 2 threads; the compositing would add
  seconds. I did not measure it with all 16 threads.
- **The OptiX column** is the same tool, run by a throwaway launcher in the git-ignored scratch folder (not
  committed). After every `stage.reset()` the launcher switches Cycles to OptiX on the 3090 only, with
  `denoising_use_gpu = True`. No pipeline file was modified, and the run stopped at the same font error.
- **Same pictures:** compared with the CPU parts, the mean difference is 0.03–0.27 / 255 (the key image,
  turnaround, face, portrait, night world and a pose), and the 99th percentile is 1–3 / 255. The GPU gives
  the same picture 30 times faster, or about 30 times the samples in the same time.

**Every place the tool assumes Linux**, with what happened here:

1. **Fonts: the only hard failure.** `common.py:36-37`:
   `FONT_DIRS = ['/usr/share/fonts/truetype/liberation', '/usr/share/fonts/truetype/dejavu', '/usr/share/fonts/truetype/freefont']`.
   - Error: `FileNotFoundError: LiberationSerif-Regular.ttf` (`common.py:60`, reached from
     `compose.py:22` / `:35` / `:80` and `board.py:480`). There is no environment override.
   - None of `LiberationSerif-*.ttf`, `LiberationSans-Regular.ttf` or `DejaVuSansMono.ttf` exists in
     `C:\Windows\Fonts` or in the user's fonts folder.
   - The bpy wheel carries only WOFF2 fonts (`bpy\5.3\datafiles\fonts\DejaVuSansMono.woff2`, `Inter.woff2`,
     Noto), not these TTFs.
   - Proposed fix: commit the Liberation and DejaVu TTFs (free licences) into the pipeline and look there
     first. Windows' own Times New Roman or Arial would change the board's look.
2. **Scratch default** `common.py:16`: `SUNTURN_CHARACTER_SCRATCH` defaults to `'/tmp/sunturn-character'`.
   - It worked here only because the variable was set.
   - Unset, `/tmp/...` becomes `C:\tmp\...` on Windows, at the drive root.
   - Proposed fix: `tempfile.gettempdir()`.
3. **Decoder tools default** `common.py:18` and `cozykit/tools/gltf_decode.mjs:16`: `SUNTURN_TRIPO_TOOLS`
   defaults to `'/tmp/sunturn-tripo-tools'`. The same applies to the install hint in `common.py:102` and the
   install line in `docs/COZYKIT.md` §4.
4. **Node: no problem.** `shutil.which('node')` finds `node.exe`. The decoder's `createRequire` and
   `pathToFileURL` handle `C:\` paths, so `subprocess.run(['node', …])` works as written.
5. **Device and threads** `stage.py:18` / `:35-37`: `THREADS = 2`, `sc.cycles.device = 'CPU'`,
   `threads_mode = 'FIXED'`. This is the switch the Linux side adds. Three details:
   - `reset()` calls `read_factory_settings`, which also resets the Cycles add-on preferences, so the GPU
     device must be chosen **after every reset**, as the launcher does;
   - enable only the OPTIX entry of the 3090; the CUDA and CPU entries are listed too;
   - set `denoising_use_gpu = True`.
6. **Run lines in the docs:** `board.py:4`, `compare.py:4` and `README.md:13-37` say
   `/opt/sunturn/venv/bin/python` and `nice -n 10`. On this PC the interpreter is
   `C:\Sunturn\.render-venv\Scripts\python.exe` and there is no `nice` (`start /low` is the nearest).
7. **Output paths:** the tool makes `--out` absolute (`board.py:59`) and the scratch folder came from an
   absolute variable, so Blender wrote everything where it should, with backslashes and all. But a
   *relative* `SUNTURN_CHARACTER_SCRATCH` would hit the drive-root trap of section 2. Make it absolute
   (`os.path.abspath`) once in `common.py`.
8. **Default output inside the repository:** `previews/character/<id>/` (`common.py:15`). This is not
   Linux-specific, but on a render-farm PC a scratch folder is the safer default; I used `--out`.

## 4. Blocked, and what the owner would have to do

- **Nothing blocked the set-up or the renders.** No installer or permission prompt was needed.
- **One left-over for the owner:** the relative-path trap above put one 2 MB test picture in
  `C:\.render-scratch\proof\`. My command to delete that folder was blocked (a path at the drive root is
  protected), so I did not work around it. **Owner: you can delete the folder `C:\.render-scratch` (Türkçe:
  `C:\.render-scratch` klasörünü silebilirsiniz; içinde yalnızca bir deneme resmi var).**

## 5. Recommendation

**Yes, with these changes.** The PC matches the Linux toolchain exactly (Python 3.13, bpy 5.3.0, numpy 2.5,
pillow 13, scipy 1.18, plus Node) inside the project folder. On the 3090 it renders the same pictures about
25–30 times faster than its own CPU: a 1080p / 256-sample frame in 5.5 s, 4K / 512 in 39 s, a whole
character board in 20 s.

What the Linux side should change before sending finals here:
1. **A device switch** in the shared render set-up (`character/stage.py` and the other `sc.cycles.device =
   'CPU'` sites: `cozykit/studio.py`, `charmotion/render.py`, `previz/kf1/build_kf1.py`,
   `assets/cal/build_cal.py`). For example, an environment variable `SUNTURN_CYCLES_DEVICE=OPTIX` would set,
   after every factory reset, `compute_device_type = 'OPTIX'`, enable only the OPTIX entry of the 3090,
   `scene.cycles.device = 'GPU'` and `denoising_use_gpu = True`. Render several frames per process: each new process pays about
   0.5 s of kernel loading (1.9 s the first time ever) plus the scene set-up.
2. **Fonts in the repository**, or a font-folder variable, because the boards fail without them.
3. **`/tmp` defaults** replaced by `tempfile.gettempdir()`, and **output paths made absolute** before they
   reach Blender.
4. **`RenderKur.bat`** from the commands of section 1, and a matching "render job" line for each tool (the
   venv's `python.exe`, the two environment variables, `--out` into `.render-scratch`).

Practical limits:
- **The 3090 also drives the owner's display.** About 2.9 GB of VRAM is in use before a render starts, which
  leaves over 20 GB. A render and an Unreal session should not run at the same time.
- **Results travel through git under the 8 MB limit.** The 4K proof PNG is already 7.6 MB. Finals should come
  back as JPEG (or 16-bit PNG crops), with anything larger in a git-ignored `_big/` until there is another
  route.
- **Someone has to run the jobs:** a PC session like this one pulls a job, renders and commits the result.
