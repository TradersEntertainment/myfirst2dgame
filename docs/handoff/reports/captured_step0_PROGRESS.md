# Captured motion, step 0 — progress

- 2026-11-29 STEP 1 done: CMU mocap reached over http://mocap.cs.cmu.edu (https://mocap.cs.cmu.edu refused by the
  proxy, curl code 000 with the proxy's "establish a secure connection" page). 10 files (3.0 MB) in
  pipeline/charmotion/captured_step0/data/ with LICENCE_AND_SOURCE.md (licence verbatim). Subject 143 for
  walk/run/stop/start/pacing-turn/jumps, 141_20 "Waiting" for idle. The clips are 60 fps (the site lists 120;
  the jumps' flight time against gravity says 60).
- STEP 2 done: pipeline/charmotion/captured_step0/amc.py (ASF/AMC reader, FK) and draw_captured.py (writes the
  lab's sheet JSON; draw_motion.py unchanged). Build: `python draw_captured.py --out build/sheets_captured.json`
  then `python native/demo/draw_motion.py strips --dump .../build/sheets_captured.json --out ... --prefix cap_`.
- STEP 3 done: all four strips looked at. Fixed: pole along the forearm leaned back (now upright, a third of the
  forearm's tilt); scarf thrown sideways at the turn (chain clamp now kills velocity). Left as captured: the
  waiting subject gestures and shifts her feet; the pole follows her hand in those gestures.
- HAND-OVER done: /tmp/mv_cap/P1-4 (captured), Q1-4 (lab, new_1..4 from today's make motion_sheets); copies and
  README in previews/feel_lab/captured_step0/. Note: make motion_sheets rewrote previews/feel_lab/motion/*.png.
