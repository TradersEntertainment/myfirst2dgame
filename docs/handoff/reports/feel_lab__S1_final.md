# Feel lab pass S, stage 1 (the stone) — final report

Brief: `docs/handoff/briefs/feel_lab_passS_strip_stone.md`. PC brief: `docs/handoff/briefs/feel_lab_pc_roundS.md`.
Progress log: `docs/handoff/reports/feel_lab__S_PROGRESS.md`. Date 2026-11-29.

**Sahip için:** Şeridin önündeki düz koyu kutular artık sokağın kendi taş duvarı: moloz taş, kesme taş payandalar,
eski sıva yamaları, su ağızları, demir halkalar, kökler; her basamağın üstünde bordür taşı. Evlerle aynı akşam ışığında
ve aynı renk ayarıyla boyandı; 18 kart. PC'de henüz denenmedi.

## The wall, left to right (game x)
Rubble in ten stretches of different stone size (no two alike), broken by five dressed piers (29.4, 43.2, 60.9, 76.2,
88.8) and two coursed dressed stretches (47.8-53.6, 80.4-84.6), all in the street's kerb stone; old lime plaster at
36.0, 55.6, 66.8, 91.0; drain mouths with wet tongues at 33.3, 45.6, 57.2, 71.0, 86.4; dark iron rings (faint rust
run) at 40.1, 64.6, 82.2; roots hanging from the joints at 31.6, 47.4, 63.2, 73.9, 90.2. Damp darkens it toward the
foot, moss in the low joints. No brass, lantern, ledge or post. The kerb: one course of long dressed stones, 0.18 m,
its worn lip lighter, laid along every top.
Picture: x 24 to 96 (the brief said 78; the blocks run to 93.6 and the camera sees to ~95), y -4 to 2.2, plus the end
walls' upper parts (to y 4 and 6). Orthographic, 100 px/m, round-3 dusk (backdrop.build), backdrop.grade_card,
with WALL_GAIN 1.25 and a warmer white balance before the grade (the wall faces only the sky).

## The cards
18 cards `bkd_serit_0..17`, opaque, at z -0.81 (1 cm in front of the faces), the cut's back `bkd_serit_15` at z 0.59
(x 51.4-52.4, darker x0.55), nits 1.1 (the house row's). Largest `bkd_serit_16` 40.6 x 3.54 m (4060 x 354 px).
probe_feel.json's backdrop: 22 cards far to near. Lane-top tint #313D44 -> #49555F (kerb stone seen from above).

**Rebuild:** `cd pipeline && /opt/sunturn/venv/bin/python -m previz.street.strip --part wall,pillars,kerb && /opt/sunturn/venv/bin/python -m previz.street.strip --assemble && /opt/sunturn/venv/bin/python -m cozykit.strip && make -C ../native/demo probe_feel && /opt/sunturn/venv/bin/python ../native/demo/draw_street.py --dressed`
(cards only, from the delivered pictures: `cd pipeline && python -m cozykit.strip && make -C ../native/demo probe_feel`).

## Checks
`make -C native/demo test JOBS=3`: five configurations green, lint 0 findings; A/B/goal replay to 687493cdf1204f21,
e8476e68a6db4556, 34c1bfed92fb8254. Gate (worktree, GATE_JOBS=3): all 12 steps green, 399 s.

## Unverified until the PC round
The import of the 18 GLBs, their brightness at nits 1.1 against the house row, the lane-top tint #49555F (chosen from
K2's measured response), the frame rate with 22 cards, the zip. No C++ or setup code changed.

## Still weak
The dressed stretches carry large dark blotches (the stain noise at world scale); the rubble faces are a little
graphic at 1:1; the tops are still one flat tint; the cut's side faces stay flat dark; composites are drawn, not lit.
