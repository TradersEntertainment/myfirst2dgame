# Springs worth watching (lale-body part B, 2026-11-28)

- `compare_<moment>.jpg` — landing, stop, jump, run, strike, wind: three rows each (BEFORE: today's core with the draft
  clips; AFTER springs only; AFTER keyed + springs), slow-motion strips with silhouettes. Single strips in `strips/`.
  Turn and kneel are missing: the draft has no clip for them (part C).
- `judge/before_core_draft_report.*`, `judge/after_v2_report.*` — the judge kit's motion sheet on the same test sequence
  (M-5 failures: 13 of 27 → 2 of 27; the 2 are 3 tip-frames of one back tail).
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
