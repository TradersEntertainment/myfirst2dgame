# Captured motion, step 0 — the blind comparison (DIRECTOR_NOTES 47)

P1-P4: captured human motion (CMU mocap, licence in pipeline/charmotion/captured_step0/data/LICENCE_AND_SOURCE.md)
drawn through native/demo/draw_motion.py unchanged, by pipeline/charmotion/captured_step0/draw_captured.py.
Q1-Q4: the lab's present body, previews/feel_lab/motion/new_1..4.png as `make -C native/demo motion_sheets` wrote
them on 2026-11-29 (copied, not redrawn). Same scale (130 px/m), same 1.8 m cells, same parts and tints.
The jury copy is /tmp/mv_cap/ (same eight files). Cell numbers are the small index in each cell; in P they
restart at 0 for every row group (segment); one cell = 1/30 s, idle 1/5 s.

| Strip | Segment | Clip (mocap frames @ 60 fps) | Cells |
|---|---|---|---|
| P1 | walk | 143_32 "Walk", 100-180 | 0-40 |
| P1 | run | 143_01 "Run", 10-98 | 0-44 |
| P1 | run to a sudden stop | 143_02 "Run to Stop", 46-150 (stop from cell ~12) | 0-52 |
| P2 | walk and turn around | 143_29 "Pacing", 226-330 (turn about cells 12-37) | 0-52 |
| P2 | start from standing | 143_03 "Start to Run", 112-210 | 0-49 |
| P3 | standing jump | 143_06 "Jumping Heights", 226-302 (landing 27-38) | 0-38 |
| P3 | forward jump after a short run, landing | 143_05 "Jumping Distances", 150-276 (jump 32-50, landing 49-63) | 0-63 |
| P4 | waiting, every 1/5 s | 141_20 "Waiting", 0-600 | 0-300 |

Q: 1 walk 7-55, run 56-98, skid stop 99-118; 2 turn at a run 10-41, start 57-84, standing about-face 113-134;
3 standing jump 3-32, running jump 39-69, hard landing 95-128; 4 idle 6-300, strike 333-362, pole plant 404-447.

What was done to the capture: turned so she travels +X (mirrored so her right side faces the camera, as the
lab's), scaled to 1.70 m, floor from the clip's 10th-percentile lowest sole, frames whose boot would sink lifted
out; foot slides NOT cleaned. Braid, scarf end and coat panels: spring chains simulated in Python. Pole: through
the right hand, upright, tilting with a third of the forearm's angle (max 25 deg) on a spring.
Not in P (the clips have none): a jump down from height, a sprint, a strike, a pole plant.

## The result (2026-11-29, three blind viewers, the lab's present body beside it)
Captured clips drawn our way: **alive 4.3, want to go on watching 3.7**. The lab's body (pass L2): **7.0 / 7.0**.
All three viewers said the lab's body moves more like a real person. What held the captured figure back, in
their words: "the torso stays stiff and upright, with the pole held vertical against the body; walking and
stopping look like a rigid figure moving only its legs". The lab's strips they saw are
`previews/feel_lab/motion/new_1.png` to `new_4.png` (not copied here). Read with `DIRECTOR_NOTES.md` 48.
