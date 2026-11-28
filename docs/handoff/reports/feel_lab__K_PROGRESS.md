# Feel lab pass K — PROGRESS (street backdrop cards)
Brief: docs/handoff/briefs/feel_lab_passK_street_cards.md
## Steps
- [x] 0 read context (test_* tiles only so far, rects in GAME x, front z 2.5 ppm 20, far z 200)
- [x] 1 cards as assets: pipeline/cozykit/cards.py (python -m cozykit.cards), profile profiles/backdrop.json (4096 px), validate.py V09 allows MASK on a backdrop emit slot; inputs copied to pipeline/backdrop/gurup/ (test tiles first; at 18:15 the artist's FINAL tiles were there: rebuilt from them with the one command, 4 cards, front 2150/3225/2225 x 1550, far 3200x2240); 4 cards bkd_gurup_front_0..2, bkd_gurup_far_0 in meshes/bkd, previews/assets/bkd, assets.json merged; validate green
- [x] 2 portable: st_feel_lab.h LabCard/LabStatic, cards_from_backdrop_json, read_probe_feel_backdrop, backdrop_frame_statics, set_goal_end_hour; feel_tool probe-json --backdrop (Makefile BACKDROP); test_feel_b backdrop_cards; gcc20 run green, 3 records replay
- [x] 3 dusk dressing in feel_tool (start 18.3, goal_end_hour 20.6, lane top #3A3B3E, blocks #4B4741, chalk #C2BBAE, plane + white dressing dropped) — tints to re-check against reference pictures (step 6)
- [x] 4 shell DONE (mock green): SunturnProbe.h/.Demo.cpp PlaceFeelBackdrop, LoadFeelLab reads backdrop, DrawFeelLab StaticEmission, HUD Ink cream, AssetLibrary.h HasManifestMesh, Director 2 calls. setup DONE: config BACKDROP_ROOT/mesh_root_for, importer dest + cards.after_import log, manifest accepts Backdrops, sunturn_setup/cards.py use_unlit_cards/use_imported_cards, materials.py card = M_Sunturn_Card; fake + test_setup (72 OK)
- [x] 5 what ships (in the report §7 and PC brief §5)
- [x] 6 reference pictures: native/demo/draw_street.py (make street_previews) -> previews/feel_lab/street_behind_{35,54,62,70}.jpg, looked at (tints readable)
- [x] 7 PC brief docs/handoff/briefs/feel_lab_pc_roundK.md
- [ ] gate + final report

- REAL RUN done 18:15 (final tiles): `cd pipeline && /opt/sunturn/venv/bin/python -m cozykit.cards --copy-from /home/user/myfirst2dgame/previews/street/backdrop/backdrop.json && make -C ../native/demo probe_feel street_previews`
- TECH_SPEC 6.1 bullet "Backdrop cards" added.
- NEXT: PC brief feel_lab_pc_roundK.md, final report feel_lab__K_final.md, full `make -C native/demo test`, gate.
- DONE: demo tests green, gate green (432 s, HEAD cb1f9dd), table in feel_lab__K_final.md §10.
