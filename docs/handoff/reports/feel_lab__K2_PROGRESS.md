# Feel lab pass K2 — progress

Brief: `docs/handoff/briefs/feel_lab_passK2.md` (saved unchanged). Worktree `/home/user/wt/feel-j`, HEAD 6452296 at start.

- [x] 1. Read the K report, the PC round K report and stills (`street_54.jpg`, `street_zone1_start.jpg`) against
      `previews/feel_lab/street_behind_54.jpg`; the sky table (`SunturnProbeSky.cpp`), the rig (`SunturnSkyRig.cpp`),
      `DrawFeelLab` / `BuildFeelLabUi`. Findings: the dusk row's shadow offset (0.012, 0, 0.025) and pink fog / sky-light
      tint make the purple; the moon (the only light near dusk besides the twilight floor) stands BEHIND the scene
      (+Z 0.42), so the strip is back-lit; the zone-1 pillar is the west end wall (x 26-26.6, top y 6).
- [x] 2. Portable `look` (st_feel_lab): `LabLook`, `read_probe_feel_look`, `apply_lab_look`, `lab_words_cream`; test `street_look`.
- [x] 3. Generator writes `look`; dusk chalk #CFC9BD (also the zone-3 dressing posts); west end wall drawn to y 4
      (collision unchanged); probe_feel.json regenerated; references 35/54/62/70 redrawn.
- [x] 4. Shell: look applied in `DrawFeelLab`; ink rule in `BuildFeelLabUi`; `FeelLook` member.
- [x] 5. `make -C native/demo test` (5 configs) green; mock compile green; digests unchanged.
- [x] 6. PC brief `docs/handoff/briefs/feel_lab_pc_roundK2.md`; report `feel_lab__K2_final.md`.
- [x] 7. Gate: the first attempt stopped at `snapshot` (files not yet committed) and was cancelled; one full run on
      38f076b: all 12 steps green, 306 s (table in the final report). Pass K2 done.
