# Pass O, the strike as a move: the strips at the pass's close (DRAFTS, drawn on Linux, not the game)

Drawn by `native/demo/draw_breath.py` from the showpiece record (`feel_playthrough_breath_replay.txt`) with the
breath's style on, from this tree's gcc20 `feel_tool` at the end of pass O round 3. Every glow is drawn the way PC
round N showed the engine draws it (a nearly solid disc about two thirds of its quad across, white well above level
1) under the lab's one gain `lab_glow_gain` 0.12; a point light is not drawn (on the engine's cards it does nothing).
Glows are drawn over her body: whether the engine depth-tests them is not known yet.

| file | what | steps | between cells |
|---|---|---|---|
| `new_1.jpg` | the beginner: one tap jump, one strike on post 1's lamp, the landing | 116 to 260 | 8 steps (1/15 s) |
| `new_2.jpg` | the vault over bollard 1 and the upper route (bar, crown) | 268 to 556 | 8 steps |
| `new_3.jpg` | the long line: links 4 to 12, the place's answers (the game camera's size) | 1196 to 1580 | 8 steps |
| `new_4.jpg` | the exhale after sixteen links | 1716 to 1900 | 8 steps |
| `new_5.jpg` | close, twice the size: the beginner's strike (contact 126, frozen 127 to 132) | 116 to 162 | 2 steps |
| `new_6.jpg` | close, twice the size: the vault (plant 294, deepest bow 314, release 329) onto post 2 | 286 to 380 | 4 steps |
| `new_7.jpg` | close, twice the size: the chain (post 3's port 1206, the bell 1238, post 4's port 1272) | 1198 to 1290 | 2 steps |
| `new_8.jpg` | close, twice the size: the landing after the long line (touchdown 1761), the catch and the rise | 1745 to 1849 | 4 steps |

Cells run left to right and row by row; the small number is the cell's index. A cell in which nothing moved is not
drawn again (the cell before would carry "×n"); none of these eight has one. Cell k of a strip is the step
`first + (k - 1) x between`: the showpiece's marks `s1_contact_2` (128), `_8` (134), `_16` (142) are cells 7, 10 and 14
of `new_5.jpg`; `s2_vault_bow` (314) is cell 8 of `new_6.jpg`; `s3_bollard_hit_2` (1350) falls between cells 20 and 21
of `new_3.jpg`; `s3_landing_2` (1764), `_10` (1772), `_30` (1792) fall between cells 5/6, 7/8 and 12/13 of `new_8.jpg`.

What round 3 changed (the two juries' words are in `docs/handoff/reports/feel_lab__O_final.md`): the contact's burst
(a cream-white core about 0.30 m across, full through the hit-stop, gone within six steps of its end, with 14 to 16
spark streaks thrown out in a full fan, each out within twelve steps; past the point, away from her, when the point is
in front of her chest) and the ribbon's band (the tip's last twenty moving steps, brightest at the tip, fading to
nothing). The jury files of the three rounds were in `/tmp/mv_o1`, `/tmp/mv_o2` and `/tmp/mv_o3` and are not kept.
