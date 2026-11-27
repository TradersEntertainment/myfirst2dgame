# Brief: KF1, round 2 — from a 5-to-6 to a frame someone stops for

From the creative director, 2026-11-27 (late night). You are a senior environment / lighting artist and
technical artist on SUNTURN (Gündöndü), an atmospheric 2.5D game FOR ADULTS (Unreal Engine 5; art built through
a Blender pipeline). A real, wanted, multi-hour job under the owner's standing brief.

## Why
Round 1 built the first frame of the new look, "Saatli, 05:17, dedenin feneri" (`previews/kf1/KF1_B.jpg`,
`KF1_A.jpg`, three details; report `pipeline/previz/kf1/REPORT.md`; passes `previews/kf1/PASSES.md`). Three
strangers then looked at it (`previews/kf1/BLIND_KF1.md` — read it first, in full): they confirmed the
direction (adult, lonely, a return, the eastern Mediterranean) and scored the execution **5, 6 and 5.5 out of
10**. Minutes before, the owner had said (translated): *"Pay attention to the background landscapes — and make
them artistic"* and *"I should not have to say this kind of thing; fill the gaps yourself, for an AAA game."*
This round closes every gap the strangers named, and the ones they did not.

## Read first
`previews/kf1/BLIND_KF1.md`; `docs/QUALITY_BAR.md` if it exists by the time you start (binding);
`docs/design/DIRECTION_V2.md` §4 (4.6, 4.6b, 4.6d "the backdrop is a painting"); `docs/design/VISTAS.md` and
`docs/handoff/briefs/vista_kf1_integration.md` if they exist (the vista team's backdrop for this very frame, with
a true sky from `pipeline/sky/`); `docs/design/LOOK_FRAME_BRIEF.md`; `docs/ART_DIRECTION.md`;
`docs/design/character/LALE.md` (her design v2) and the selection report of her round 1 if it exists
(`docs/handoff/reports/lale__round1-selection.md`: which model to use); the round-1 report and code in
`pipeline/previz/kf1/`; `docs/COZYKIT.md`.

## The fixes, in order of effect (each has a gate; a fix is not done until its gate passes)
1. **The two people are the picture.**
   - *Lale* is read as "a man in a hat" by three of three. Replace the draft figure by the chosen round-1 model
     (or, if no selection exists yet, `pipeline/_explore/lale_round1/lale_r1_c` or `_a`), posed as the brief says
     (looking up, hands in the coat pockets, weight on one leg), with our stand-ins from her design: the red band
     at the throat, the doubled braid loop at the nape, the bag strap. Light her so that she is a person: the
     lantern as a three-quarter key on cheek, jaw and the red band; a thin cool rim on the far side.
     **Gate:** three fresh viewers (no project context) asked "who is this, what are they doing?" at the game
     camera's size say *a woman*, and name the looking-up.
   - *The neighbour* stands INSIDE her room at the window, nothing of her crossing the frame; her room's lamp is
     on — she is inside the lantern's hour, where it is 18:47 — so the window above the pool is a warm, dim
     interior (a wall, a curtain's edge, a shelf, the lamp itself out of sight) and she is seen against it and by
     it. Re-shade her so that she belongs to the scene (the generated photo-scan face is graded down, softened in
     the same light). **Gate:** all three viewers notice her at first look in Frame A and nobody says "pasted".
2. **Both clocks must be read.** Shop clock 6:47, tower 5:17: hour hand short and broad, minute hand long and
   thin, no long counter-tails, twelve clear marks, enough contrast between hands and dial at night.
   **Gate:** three fresh viewers read each within five minutes of the truth from the frame at 1920 wide (the
   tower in B, the shop clock in A and in the detail).
3. **The backdrop** — take the vista team's layered 05:17 backdrop and true sky if they exist; otherwise rebuild
   by their bible's principles: no box houses with black holes, no stepped contour terraces; layers of air; a
   drawn skyline; the town's few far windows as a constellation; the sea opening. **Gate:** the backdrop alone
   (`backdrop_study.jpg`) is called a picture, not a model, by the viewers ("what is this from?").
4. **Windows that are lit have rooms behind them.** The bakery: steamed glass, the shape of a man working, a
   shelf of loaves, light spilling onto the cobbles and falling off — or dimmer; never a light-box.
5. **The game camera (Frame A).** The lower 40 to 60 percent is empty ground. Propose and render two versions:
   (a) the brief's camera with the street made worth its space (gutter line, leaves, the chairs, the cat, a
   handcart's shadow, the wet walking line stronger) and (b) a camera whose look-at height is raised so that the
   ground line sits in the lower fifth and the wall, the roofs and the land take the rest (the heroine will
   later bounce four metres up lamp posts: the frame needs that room). Say which you would ship.
6. **Cheap things named by the viewers:** the leaf cards at the top edge and the plane's trunk (rebuild with the
   kit's foliage and a real bark surface or remove), the "purple cube" (the tortoise's lantern must read as a
   small lantern on a tortoise), the wall's blotch pattern on the right, the lantern's light that "stops like a
   decal" (light in air: a faint cone in the damp, the cobbles and the figure receiving it).
7. **Exposure for small screens.** The night stays a night, but at 320 pixels wide the pool, the woman in the
   street and the window above must still read. **Gate:** a 320-pixel version in which a viewer names those three.
8. **The second detail no one asked for:** find the three weakest 300 × 300 pixel squares of each final yourself
   and make each hold something someone made on purpose.

## Rendering
Develop here on the CPU at small sizes as in round 1. If `docs/handoff/pc_runs/2026-11-27/render1/REPORT.md` says the
owner's PC can render (bpy with Cycles on an RTX 3090), make `pipeline/previz/kf1` run on Windows from a fresh
checkout (no `/tmp` or `/opt` paths outside environment variables; staged assets under a git-ignored folder in the
repository; a device and quality switch read from `SUNTURN_RENDER_DEVICE` and `SUNTURN_RENDER_QUALITY`) and write
`docs/handoff/briefs/kf1_pc_finals.md` so that the helper there renders the finals at 3840 × 2160 with 512 samples
or more. Finals: `previews/kf1/KF1_B_r2.jpg`, `KF1_A_r2.jpg`, the three details, `backdrop_study_r2.jpg`, and a
before / after sheet for the owner (`previews/kf1/once_sonra.jpg`) with one Turkish line per pair.

## Blind viewers
You run them yourself with the Agent tool: agent type `Explore` (it has no project context), a neutral copy of
the pictures in a scratch folder, the questions of `previews/kf1/BLIND_KF1.md` plus the gates above; never show
them a file path that names the game or the test. Record raw answers in `previews/kf1/BLIND_KF1_r2.md`.

## Conditions
As round 1 (`docs/handoff/briefs/kf1_look_frame.md`): you write `pipeline/previz/kf1/`, `pipeline/assets/{sat,chr,cmn}/`,
`previews/kf1/`, `previews/assets/`, final assets in `Sunturn/SourceAssets/meshes/`, `Sunturn/Content/Sunturn/Data/probe_kf1.json`,
`docs/handoff/briefs/kf1_pc_round.md` (update it for what changed) and scratch under `/tmp/sunturn-kf1/`; additive
kit changes with tests; no git command that changes state; `nice -n 10`, two threads, never two renders at once;
look at every picture you make; report honestly.

## Final answer (plain text, complete — it is saved as your report)
Per fix: what you did and whether its gate passed (with the viewers' words); what you saw in each final; the
before / after in five lines; the strangers' new scores; what is still short of the bar and the next change that
would raise it most.
