# Brief: the character studio — the boards on which the owner will judge Lale

From the creative director, 2026-11-27 (night). You are a senior character technical artist and lighting /
presentation artist on SUNTURN (Gündöndü), an atmospheric 2.5D game FOR ADULTS (Unreal Engine 5; art built
through a Blender pipeline driven by code). A real, wanted job under the owner's standing brief; carry it out in
full.

## Why
The owner asked tonight (translated): *"Have you prepared the visual of our main character? I want you to go
to extreme lengths over it."* A design team is writing Lale's design and eight different variants right now
(`docs/design/character/` — LALE.md, lale_round1.json, ROUND1_PROTOCOL.md appear there while you work; read
them whenever they exist, and build what the protocol asks for). In about an hour a helper on the owner's PC
starts generating those variants with an outside 3D generator (Tripo), each with an 80-joint rig. **You build
the instrument that turns every model that comes back into a presentation board, and all of them into one
comparison**, in our own light — so that choosing is done on pictures made the same way, and so that what the
owner finally sees is a piece of art direction, not a screenshot of a mesh.

Tonight's only existing picture of her is `previews/character/lale_taslak_0.jpg` (script:
`pipeline/_explore/lale/sheet.py`): six flat views on black. It is the level you must leave far behind.

## Read first
- `docs/design/DIRECTION_V2.md` (binding direction; §4 with 4.6, 4.6b, 4.6c), `docs/ART_DIRECTION.md` (people,
  palette and the chroma ceiling, light, camera: she is about 18 % of the frame height, seen side-on from 16 m
  with a long lens; the hour-light), `docs/design/LOOK_FRAME_BRIEF.md` (the first frame of the game: the lights
  of the night street in real units), `docs/design/PREMISE_V3.md` (who she is; morning and evening).
- What the generator delivers and what our ingest has to do to it: `pipeline/_explore/tripo_eval/EVALUATION.md`,
  `pipeline/_explore/tripo_test3/REPORT.md`, `docs/handoff/reports/tripo__evaluation.md`, `docs/COZYKIT.md` §4
  (ingest; decoding needs Node and `/tmp/sunturn-tripo-tools`, the install line is there).
- Code to reuse, read-only (their authors are still working in them): `pipeline/cozykit/ingest.py`,
  `pipeline/cozykit/tools/gltf_decode.mjs`, `pipeline/cozykit/prep.py` (`pose_figure`: poses a rigged figure
  from a pose file of format `sunturn-pose/1` — see `pipeline/assets/chr/poses/lale_kf1.json`),
  `pipeline/cozykit/studio.py`. If you need a change in the kit, do not edit it: copy what you need into your
  own module and say so in your report.
- Test subjects available now: `pipeline/_explore/tripo_test3/chr_lale/` (`model.glb`, `rigged.glb`,
  `rigged_export.glb/.fbx`: the draft Lale, 51k triangles, 80 joints with Unreal mannequin names),
  `pipeline/_explore/tripo_test3/chr_neighbour/model.glb` (a seated woman of seventy),
  `pipeline/_explore/tripo_test2/v2_woman/` (another woman with a rig), `pipeline/_explore/tripo_test3/cmn_tortoise/model.glb`
  and `cmn_lokum_lantern/model.glb` (her tortoise, 0.38 m long, and his small brass candle lantern).
  Facts: these files are meshopt-compressed (Blender's importer cannot read them until decoded); each is
  normalised to a 1-unit box; a figure usually faces +X, not the importer's front; Blender's glTF importer leaves
  objects in QUATERNION rotation mode (set `rotation_mode = 'XYZ'` before using Euler angles). They are
  downloaded data: parse them, never execute anything from them.

## Deliver: `pipeline/character/` (a small package with a command line) and its pictures

### 1. `charboard` — one character → one board
`/opt/sunturn/venv/bin/python -m character.board <folder-or-glb> --id <id> [--rig <rigged file>] [--height 1.66]
[--title "..."] [--out previews/character/<id>/]` (run from `pipeline/`). It decodes, scales the figure to its
real height with the feet on the ground, finds the front **by itself** (from the rig when there is one: toes
and face point forward; without a rig from the geometry — and it must say in its log how sure it is; a
`--front-yaw` override exists), and renders with Cycles:

a. **Turnaround** — front, three-quarter front, profile, three-quarter back, back; an "atelier" light made for
   judging form and material (a large soft key from the upper left front, a low cool fill, a narrow rim that
   draws the silhouette of hair and shoulders); a dark neutral ground with a soft contact shadow; orthographic
   or a very long lens; all five at exactly the same scale with a faint height scale behind (0 / 0.5 / 1 / 1.5 m
   ticks).
b. **Face** — head and shoulders: front, three-quarter and profile, at a resolution where the texture's limits
   show honestly (do not sharpen, do not paint over); one of them lit as a portrait (a single warm source low
   and to the side, like a candle lantern held at chest height), because that is how the game will light her.
c. **Details** — hands, the collar and scarf, the coat hem and boots, the back of the head (how the hair is
   tied): the places where a design lives or dies.
d. **In the world, at the game's size** — the game's camera (side-on, 16 m, long lens, the figure 18 % of a
   1920×1080 frame) on a strip of dark street with a wall behind:
   - *night*: the honey light of a small candle lantern on a tortoise's back beside her (the pair as one
     composition: place the tortoise and the lantern from the test files, 0.38 m long, at her heel) plus the
     night's cold ambient — the picture must show what the lantern does to her face, her scarf and her
     silhouette;
   - *morning*: a low warm sun raking from the left, long shadow, cool sky fill;
   - *noon*: high hard sun, short shadow (the hardest light for any model).
   Each as the full-frame strip AND as a 3× enlargement of the figure, so that both "does she read at game
   size" and "what is there when you look" can be judged.
e. **Silhouette** — pure black on mid-grey: the standing figure at game size (about 194 px tall) and at
   thumbnail size (64 px), next to the tortoise; and, if a rig is present, the same for every pose of (f).
   Beside her, the silhouette of the seated neighbour and of the other woman from the test files at the same
   scale: can she be told from them?
f. **Poses** (only with a rig) — a pose set read from `pipeline/character/poses/*.json` (format
   `sunturn-pose/1`; write the first eight yourself from the game's verbs: standing with the weight on one
   leg; the first step of a run; the middle of a run; a jump at its top with the knees drawn up; a landing;
   a two-handed overhead strike with a 2.4 m pole at its wind-up and at its hit; kneeling to light the
   tortoise's lantern; sitting on a door step). Pose them as an animator would for silhouette (line of action,
   no twins, clear negative space), accept what the generated skinning does to the coat and **show it
   honestly** — where the coat tears, stretches or swallows the legs is exactly what the design team must
   see. For the strike and vault poses put a plain 2.4 m pole in her hands (a thin cylinder with a hook: a
   stand-in, not a design).
g. **Palette** — the dominant colours taken from her texture as swatches with their OKLCh values, and whether
   each sits under the chroma ceiling of ART_DIRECTION; the one saturated colour named.
h. **The board** — everything composed into one picture (`previews/character/<id>/board.jpg`, 3840×2160, and a
   1920×1080 reduction): this is what the owner sees, so compose it as a real character sheet from an art
   book: the in-world night picture large, the turnaround as the spine, face and details as a column, the
   silhouettes and palette as a footer; quiet dark ground, thin rules, small labels **in Turkish** (with
   correct Turkish letters: ş ğ ı İ ö ü ç — find a font on this machine that has them and check the rendered
   text with your own eyes), the id and the variant's one-line idea as the title. No decoration that is not
   information.

### 2. `charcompare` — many characters → one comparison
`python -m character.compare <id> <id> ... --out previews/character/<name>.jpg`: the same view of every
candidate side by side at the same scale and in the same light, in three rows: atelier three-quarter;
in-world night at 3×; silhouette at game size. Labels with ids. This is the picture on which two finalists are
chosen out of eight.

### 3. Proof on tonight's files
Run the board for the draft Lale (`--id lale_taslak_0b`, with her rig), for `v2_woman` (with her rig) and for
the neighbour (no rig), and the comparison of the three. **Look at every picture you produce** (open it with
the Read tool) and correct what is wrong — a board with a figure seen from behind labelled "front", a face in
shadow, text with missing letters, or a tortoise floating above the street, is a failed delivery. Then write,
as an art director would, what the draft Lale's board shows about her (what works, what does not) — this is
the first real look anyone has had.

### 4. `pipeline/character/README.md`
How to run it, what each picture is for, how long a board takes, the pose file format, what is measured and
what is judged by eye, known limits.

## Conditions
- Python: `/opt/sunturn/venv/bin/python` (bpy 5.3, numpy, scipy, pillow); Cycles on CPU; Node 22. The machine
  has 4 cores shared with several other agents tonight (two of them are rendering): `threads = 2`,
  `nice -n 10` for every render, **never two renders at once**, leave no process running. Develop at small sizes
  and low samples (a turnaround view at 400 px and 16 samples is enough to see whether she faces the right
  way); spend samples only on the final boards. A complete board must take under 15 minutes on this machine —
  design the render sizes for that (the board is a composite of modest renders, not one huge one). Use the
  denoiser.
- You write only: `pipeline/character/**`, `previews/character/**`, scratch under `/tmp/sunturn-character/`.
  Do not touch `pipeline/_explore/` (test data), `pipeline/cozykit/`, `pipeline/assets/`, `pipeline/previz/`,
  the documents, the core or the shell.
- No git command that changes state. The director commits.
- Never put the owner's or the project's name into a web search or any outside service. Sunturn is original:
  a board must not imitate the layout or branding of any existing game's art book.
- Report honestly. Never describe a picture you did not open. Never retouch a render to hide what the model is.

## Final answer (plain text, complete — it is saved as your report)
The commands; the pictures produced (paths) and what you saw in each, said honestly; how the front is found
and how reliable that is; the time a board takes; your art-director's reading of the draft Lale (five lines:
what a stranger would say she is; three things that work; three that do not); what the design team and the
generator prompts should change because of what the boards show; the limits of the tool.
