# The rework's content — progress (stage 1: the builder, the reachability check, chapter I and its memory dungeon)

Brief: `docs/handoff/briefs/rework_content.md` (stage 1 of two). Binding: `docs/design/REWORK_2026_12.md` (§3, §4, §5,
§7, §8, §9, §10, §11, §15, §17 win). Working copy `/home/user/wt/content` (base `bde3390`). The director commits.

**Sahip için (Türkçe):** Bölüm I (Saatli) baştan kuruluyor: kodla yazılan bir bölüm tarifinden (modüller) üretiliyor,
üç kat (sokak, balkon ve damlar, gizli geçitler), üç perde, dedenin atölyesinin anı zindanı, bekçinin arenası ve
saat kulesinin tepesindeki fener. Her platformun erişilebilirliği hesapla kanıtlanıyor; bir bot bölümü gerçek
laboratuvardan oynuyor ve kaydı sabitleniyor.

## Plan (2026-12-01, evening)

1. `tools/levels/` (Python 3, stdlib + numpy): a chapter description `tools/levels/chapters/<id>.json` (modules with
   parameters) -> the chapter's probe sections, merged into the chapter file; the sections it does not own are kept
   byte for byte. Modules: street run, stair up, balcony run, roof run with gaps, hidden niche, pogo chain over a drop,
   Lokum plate door, beetle gate, crow gap, moth lamp square, gear-platform climb, seam house, forge square, keeper's
   arena, tower climb with the summit lamp (+ the dungeon's rooms). Each a function with tests; deterministic bytes.
2. `tools/levels/reach.py`: conservative jump envelopes from feel.json / combat.json (jump, double jump, dash, pogo,
   Lokum's springboard, the abilities owned at each stage), every platform and niche reachable, the critical path
   walkable; a table; non-zero exit on failure; tests (and the model checked against the lab's own arcs).
3. Chapter I (`probe_feel.json`), 150-180 m, and its memory dungeon (a region of the same file).
4. A scripted bot record through the real lab (C++, native/demo, my files), pinned, replayed in all five
   configurations; a chapter test target added to the lab's Makefile.
5. Drafts under `previews/levels/` (schematics, frames at 19 m), looked at.
6. `content__stage1.md`.

## Log

- **21:10** Read the brief, the design, A's and B's progress (B announced the Memory Bell's data: `regions[].bell`),
  the code map. Found: four existing checks pin chapter I's old content (see "Edits outside my files" when made).
- **21:40** `tools/levels/` written: `geom.py` (the pieces, the shared kit's templates copied from chapter I's file),
  `modules.py` (15 modules + the dungeon's three storeys), `build.py` (assembly, sections, the span-keeping merge, the
  backdrop's cover, the spark count, `--check`, `--route`), `jsonw.py` (deterministic numbers; members kept byte for
  byte), `reach.py`, `draft.py` (schematics, frames at 19 m, a contact sheet), `chapters/1.json`.
- **22:10** The director fixed integration B's Memory Bell data (regions[].bell, the Time Bridge a bridge row with no
  plate): chapter I's description writes it (`"emit_bell": true`); `build.py --no-bell --out <scratch>` writes the
  variant this copy's lab reads until B's code is merged (the committed `probe_feel.json` carries the bell).
- **22:30** reach.py found and the chapter fixed: a lane under the balconies with no way out (an awning added); the
  dash gap sized from the envelopes (conservative jump + double + dash 5.74 m lip to lip; 5.2 m chosen); the chasm of the
  Time Bridge 8.5 m (the optimistic model, coyote and all, crosses about 7.3 m).
- **22:50** The bot (`native/demo/chapter_bot.cpp`) found two things the model and I had missed: (1) **the body cuts back
  any drop deeper than `void_drop_depth` (4 m) below the ground she last left** (`st_body` check_void, A14.2): a roof at
  5.2 m cannot be left by dropping to the street. reach.py now models it; the roofs step down by an awning. (2) **an
  arena's fight begins when her feet pass its `enter_x` on any storey** (st_boss): the dungeon's guardian woke while she
  walked the storey below. The dungeon is rebuilt so nothing she walks lies under the arena (storeys A and B end at a
  machine block that carries the crown); see the requests.
- **23:00** Python tests: 42 (builder, modules, reach incl. the model against the lab's own arc), all pass (31 s).

## Edits outside my files (minimal; why)

The content pass makes chapter I a combat chapter with its own strike world and moves its houses: four checks pinned
the old chapter and could not stay as they were.
- `native/demo/feel_tool.cpp` `probe-owned`: the generator owns version, demo and looks of chapter I (no longer its
  "strike": the chapter's lamps are the chapter's). The Makefile's line that calls it is unchanged (its echo still says
  "and strike").
- `native/demo/test_feel_lab.cpp` `test_probe_feel_json`: chapter I's strike world is its own (it has lamps), not zone 2;
  the "combat is off by default" check reads `probe_lab.json` (the lab's strip) instead of chapter I.
- `native/demo/test_play.cpp` `test_chapters_seams_and_townspeople`: chapter I's row checks what its houses and its
  townsperson are (assets, texts, house 0 opens the dungeon, combat on); where they stand is the builder's (tested by
  `build.py --check` and the chapter's own test).

## Requests to the integration

1. **An arena's fight should begin only when her feet are on (or near) the arena's floor**: `ArenaDef` / the keeper's
   start checks `enter_x` alone (st_boss), so a chapter with storeys wakes a keeper from the storey above or below. Field
   wanted: none new; the check `|her feet.y - floor_y| <= 2.5 m` (or `enter_y0/enter_y1` in "arena"). Worked around:
   nothing walkable lies under an arena (chapter I's street arena stands alone; the dungeon's crown runs over a block).
2. **A niche's charm**: §8.3 gives chapter I no found charm (Ayna Disli II, Agir Cekic III, Son Nefes Cani IV), and a
   breakable has no field for one. For stage 2: `breakables[].charm` ("mirror_gear" ...) given once when it breaks.
3. **The shell still draws the seam houses and the townsperson from its tables** (SunturnProbeDemo.cpp, NpcDefs) at
   chapter I's old x (55.4 / 94.0, 61.6): engineer C's switch to `strip().play.seams` / `.townsperson` must land before
   this chapter goes to the PC, or the houses stand where the street no longer is.
