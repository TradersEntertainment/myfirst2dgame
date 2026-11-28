# Springs worth watching (lale-body part B, 2026-11-28)

## Status after the close-out (v3) — read this first

- **Blind round `springs_strips`: FAIL**, decisively, by the rule written below before the answers (landing AFTER chosen
  0/5; AFTER 3.5 of 10 pair choices; 5/5 viewers called an AFTER strip "stiff", "rubber" or "wire"). Answers verbatim and
  the hand count: `blind/springs_strips/`.
- **M-5: FAIL** — parity (contacts) 3.1° / 1.87° / 1.68° at 30 / 60 / 144 fps against a 1° bar (not a judge-kit
  number: the kit has no parity meter yet; `src/springlab.py parity()`); with the step test run WITH contacts the braid
  also fails settle (4 half swings) and residual (3.3°) and the back tail coat_bl reads 1.675 Hz (+20 %). On the free step
  test every spring check passes (`judge_v3/after_v3_freestep_report_report.*`), and tip-in-body frames are 0 over the
  whole keyed sequence (v2: 3).
- **v3 changes**: the braid re-posed to hang from its tie (core request R13; the "frozen hook" is gone: bones 17/13/5/9°
  from vertical standing, was 66/19/22/3°); the landing hem keyed UP at contact (54–58° world) and down within 15° at
  contact + 2 frames (60 Hz), the strip starting 0.15 s before contact; the run's front bell halved and its side flare
  cut to a third; the astrolabe turned 12° off the coat (R14); a gusty wind field (0–6 m/s); TEST clips for a turn
  and a kneel; the strips shown without the pole (`src/render_np.py`). Strips: `strips_v3/`, sheets `compare_v3_*.jpg`.
- Re-run blind rounds: `blind/springs_strips_v3/` and `blind/springs_turn/` (keys and the same pass rule inside).


- `compare_<moment>.jpg` — landing, stop, jump, run, strike, wind: three rows each (BEFORE: today's core with the draft
  clips; AFTER springs only; AFTER keyed + springs), slow-motion strips with silhouettes. Single strips in `strips/`.
  Turn and kneel are missing: the draft has no clip for them (part C).
- `judge/before_core_draft_report.*`, `judge/after_v2_report.*` — the judge kit's motion sheet on the same test sequence
  (M-5 spring/penetration checks failing: 13 of 27 → 2 of 27). **M-5 overall was and is FAIL**: frame-rate parity (≤ 1°)
  is part of M-5 and is not met (v2: 4.8° / 30° / 2.6° at 30/60/144 fps with contacts; v3: 3.1° / 1.87° / 1.68°).
- `lale_springs_measurements.json` — the numbers quoted in the report.
- `engine/*.engine.json` — the 60 Hz dumps for `docs/handoff/briefs/lale_springs_pc_round.md`.
- `src/` — the scratch prototype of the core requests (`springs_v2_body.cpp.in`, `proto_build.py`), the lab
  (`springlab.py`, `tune.py`, `seqstats.py`, `penkind.py`), the exact-root copy of the dump tool, the test scripts, the
  clip-list generator and the strip render script. They expect the scratch layout `<lb>/src`, `<lb>/bin`, `<lb>/dumps`;
  to rebuild: `python src/proto_build.py <lb>/bin/st_motion_dump_v2`, then `springlab.py src/AFTER.json --clips <v2 clips>`.
  The v2 clips are baked with `cd pipeline && python -m charmotion.bake --spec lale_v2 --tag v2` after the v2 rig is
  written to `/tmp/sunturn-charmotion/lale_v2/v2/data/rigs/lale_v2.json` (the draft rig with `specs/lale_v2.json`'s
  spring table).

## Blind round `springs_strips` (key and pass rule, written before any answer)

Folder shown: `/tmp/q8_eakbhn/` — 1.png landing AFTER (keyed + springs), 2.png landing BEFORE, 3.png run BEFORE,
4.png run AFTER. Order chosen so the "after" is first in one pair and second in the other.

Pass rule (decided 2026-11-28, before the answers):
1. **Choice:** in the pointed question, the AFTER strip of the landing pair (1) is chosen as moving more like real hair
   and cloth by ≥ 4 of 5 viewers, and AFTER is chosen in ≥ 7 of the 10 pair choices overall.
2. **Words (QUALITY_BAR M-5 / brief):** of the descriptions of the AFTER strips (1 and 4), ≥ 3 of 5 viewers use a word
   of weight or swing (heavy, wool, weight, swing, sway, pendulum, drape; ağır, yün, salın-, sallan-, sark-) and **no**
   viewer uses rubber, stiff, floaty, wire, plastic, jelly (lastik, sert, kaskatı, tel, plastik, jöle, süzül-) for an
   AFTER strip. Negated uses ("not stiff") do not count against.
3. Pass = 1 and 2. If BEFORE wins on "lively", that is recorded, not excused: the before's life comes from the stuck limit.
