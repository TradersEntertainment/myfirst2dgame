# pipeline/_explore/lokum — the tortoise's design round (LOKUM.md)

**Türkçe:** Kaplumbağanın (Lokum) tasarım turu: ölçüm araçları, ölçek çizimi, pano, üretim tarifi. Hepsi
`nice -n 10` ile, iki iş parçacığıyla, birer birer çalışır.

| file | what it does | run (from the repository root) |
|---|---|---|
| `measure_standin.py` | bbox, texture colour/roughness/metal statistics of a generated GLB | `python pipeline/_explore/lokum/measure_standin.py <glb> --json <out>` |
| `shell_numbers.py` | carapace length / width / dome height / clearance (first-pass; head detection is rough) | `python .../shell_numbers.py <glb>` |
| `project_views.py` | vertex silhouettes (side, top, front) on a 1 cm grid, no render | `python .../project_views.py <glb> <out.jpg> --length-m 0.38` |
| `scale_drawing.py` | the scale drawing of LOKUM.md 2 from its DIMS table | `python .../scale_drawing.py` → `previews/character/lokum/olcek_cizimi.png` |
| `lokum_board.py` | renders the board parts: turnaround, head, foreleg, rear, lantern, game size day/night beside the draft Lale; the carapace scaled to 0.38 m, the lantern's base on the crown, seams welded | `nice -n 10 python .../lokum_board.py --tortoise <glb> --lantern <glb> --id <id> [--draft] [--only turn,close,lantern,world] [--hours noon,night] [--dry]` |
| `compose_board.py` | lays out `previews/character/lokum/<id>/board.jpg` with the B8 notes | `python .../compose_board.py <id> --notes <b8.json>` |
| `make_round1_json.py` → `lokum_round1.json` | the generation set (3 tortoise variants, a lantern body, an image route) | `python .../make_round1_json.py` |
| `standin_*.json`, `standin_b8.json` | tonight's measurements and the checklist of the set-3 stand-in | — |

`python` = `/opt/sunturn/venv/bin/python`. Round 1 results arrive in `round1/<id>/` from the PC helper
(`docs/handoff/briefs/lokum_pc_round.md`).
