# Brief for the PC helper: a render farm on the owner's PC (Blender as a Python module, Cycles on the RTX 3090)

From the creative director, 2026-11-27 (late night).

## Why
Every picture by which the look of this game is judged tonight — the heroine's boards, the first frame of the
new look, the vistas, her first motion film — is rendered on a 4-core Linux machine with **no GPU**, shared by
eight agents: one character board takes fifteen minutes, a film is 640 pixels wide, a "final" gets 64 samples.
The owner asked for "the best of everything" and told us tonight not to wait to be told what quality needs.
Samples and resolution are most of the difference between a competent render and a picture someone stops for,
and the owner's PC has an RTX 3090 that is idle between builds. You make it usable for the pipeline's own
Python scripts, prove it, and measure it. (Unreal's own frames remain the real target; this is for the pictures
that are made in Blender: character boards, baked vista layers, previz films, key art.)

## What the Linux side uses (match it, so that pictures match)
Python **3.13.x**, the Blender module **bpy 5.3.0** (pip wheel; Cycles), numpy 2.5.x, pillow 13.x, scipy 1.18.x;
Node 22 for one helper script that decodes compressed model files (`pipeline/cozykit/tools/gltf_decode.mjs`,
installed on Linux by the line in `docs/COZYKIT.md` §4). All pipeline scripts live under `pipeline/` in this
repository and are run from that folder as `python -m <package>.<tool>`.

## Do, in this order

### 1. Set-up — project-local only, nothing system-wide
- Look for a Python 3.13 on the PC (`py -0p`, `where python`, the Unreal engine's bundled Python does not count).
  Create a virtual environment **inside the project folder**: `C:\Sunturn\.render-venv` and add the line
  `.render-venv/` to `.git/info/exclude` (local, not committed). Install into it:
  `pip install bpy==5.3.0 numpy pillow scipy` (if that exact wheel is not offered for Windows, install the
  nearest 5.3.x and report the version).
- **If no Python 3.13 is installed:** do not install one system-wide and do not touch PATH on your own. Try a
  self-contained route inside the project folder (for example the official embeddable or `nuget` Python package
  unpacked under `C:\Sunturn\.render-python\`, or `uv` if it is already on the machine) and say exactly what you
  did. If no route works without a system-wide installer, **stop this brief there** and report precisely what
  the owner would have to approve or install (one line they can act on).
- Node: report `node --version` if it exists; if it does not, do not install it — say so (the Linux side can
  commit decoded model files instead).
- If your permission system asks the owner about any of this, do not work around it: report what it asked.

### 2. Proof — one picture and the numbers
Write `tools/pc_render/proof.py` (a small bpy script; commit it): a scene with a ground, three objects with
different roughness, one small warm emitter and a cool area light, a camera with depth of field; Cycles;
1920×1080; 256 samples; OpenImageDenoise. Render it three times and record seconds for each:
(a) **GPU with OptiX** (`cycles` add-on preferences: `compute_device_type = 'OPTIX'`, refresh devices, enable
the RTX 3090 only, `scene.cycles.device = 'GPU'`), (b) GPU with CUDA if OptiX is unavailable or as a comparison,
(c) CPU with all threads. Log the device list exactly as Blender reports it, the bpy and driver versions, VRAM
used if you can read it. Save `proof_optix.jpg` (and the others if they differ visibly), `proof_log.txt`.
Also render (a) at 3840×2160 with 512 samples once, for the time.

### 3. One real tool, honestly
Try the character board tool on one of the eight candidates of the heroine that you generated tonight:
from `pipeline\`: `python -m character.board _explore\lale_round1\lale_r1_a --id lale_r1_a_pc --rig
_explore\lale_round1\lale_r1_a\rigged_export.glb` with the environment variables
`SUNTURN_CHARACTER_SCRATCH` and `SUNTURN_TRIPO_TOOLS` pointing at folders inside `C:\Sunturn\.render-scratch\`
(git-ignored locally). The tool was written tonight on Linux and has never run on Windows: it sets Cycles to
the CPU with two threads on purpose, and it needs the Node decoder. **Do not fix pipeline code on the PC**
beyond what is needed to see the first error. Report: how far it got, every place where it assumes Linux (a
path, a shell command, a missing tool) with the exact message, and how long a board would take on the CPU of
this PC if it does run. The Linux side then adds a device switch and the path fixes; you are the one who tells
us what they are.

### 4. Report
`docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`: the exact set-up commands (so that a `RenderKur.bat` can be
written from them), versions, the device list, the timing table (1080p / 256 samples: OptiX, CUDA, CPU;
4K / 512: OptiX), the proof pictures, the result of step 3 with its list of Linux assumptions, what is blocked
and what the owner would have to do, and your recommendation: can this PC serve as the render farm for finals
(yes / with these changes / no). Resize pictures as in earlier rounds; nothing over 8 MB; commit and push to the
session branch (no force-push; nothing from `.render-venv`, `.render-python` or `.render-scratch`).

## Final answer
The timing table; the versions; step 3's outcome in five lines; anything blocked; the commit ids.
