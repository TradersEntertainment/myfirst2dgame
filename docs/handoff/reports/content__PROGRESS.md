# The rework's content — progress (stage 1: the builder, the reachability check, chapter I and its memory dungeon)

Brief: `docs/handoff/briefs/rework_content.md` (stage 1 of two). Binding: `docs/design/REWORK_2026_12.md` (§3, §4, §5,
§7, §8, §9, §10, §11, §15, §17 win). Working copy `/home/user/wt/content` (base `bde3390`). The director commits.
**Stage 1 is done: the report is `content__stage1.md`.**

**Sahip için (Türkçe):** Bölüm I (Saatli) baştan kuruldu: kodla yazılan bir bölüm tarifinden (modüller) üretiliyor,
üç kat (sokak, balkon ve damlar, gizli geçitler), üç perde, dedenin atölyesinin anı zindanı, bekçinin arenası ve
saat kulesinin tepesindeki fener. Her platformun erişilebilirliği hesapla kanıtlandı; bir bot bölümü gerçek
laboratuvarda zindandaki Anı Çanı'na kadar oynadı ve kaydı sabitlendi (çanın ödülü B'nin kodu gelince sonuna kadar).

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

## Log (times from the files' own clock; the first entries are approximate)

- **20:45** Read the brief, the design, A's and B's progress (B announced the Memory Bell's data: `regions[].bell`),
  the code map. Found the existing checks that pin chapter I's old content (see "Edits outside my files").
- **21:00 - 21:40** `tools/levels/` written: `geom.py` (the pieces, the shared kit's templates copied from chapter I's
  file), `modules.py` (15 modules + the dungeon's three storeys), `build.py` (assembly, sections, the span-keeping
  merge, the backdrop's cover, the spark count, `--check`, `--route`), `jsonw.py` (deterministic numbers; members kept
  byte for byte), `reach.py`, `draft.py` (schematics, frames at 19 m, a contact sheet), `chapters/1.json`.
- **about 21:15** The director fixed integration B's Memory Bell data (regions[].bell, the Time Bridge a bridge row with
  no plate): chapter I's description writes it (`"emit_bell": true`); `build.py --no-bell --out <file>` writes the
  variant this copy's lab reads until B's code is merged (the committed `probe_feel.json` carries the bell).
- **21:33** The three edits outside my files (below).
- **21:45** reach.py found and the chapter fixed: a lane under the balconies with no way out (an awning added); the
  dash gap sized from the envelopes (conservative jump + double + dash 5.74 m lip to lip; 5.2 m chosen); the chasm of the
  Time Bridge 8.5 m (the optimistic model, coyote and all, crosses about 7.3 m).
- **21:55** The bot (`native/demo/chapter_bot.cpp`) found two things the model and I had missed: (1) **the body cuts back
  any drop deeper than `void_drop_depth` (4 m) below the ground she last left** (`st_body` check_void, A14.2): a roof at
  5.2 m cannot be left by dropping to the street. reach.py now models it; the roofs step down by an awning. (2) **an
  arena's fight begins when her feet pass its `enter_x` on any storey** (st_boss): the dungeon's guardian woke while she
  walked the storey below. The dungeon is rebuilt so nothing she walks lies under the arena (storeys A and B end at a
  machine block that carries the crown); see the requests. Python tests: 42, all pass.
- **22:07** The stage-1 record pinned: `native/demo/chapter1_record.txt`, digest `d82aca1ff0be3468` (10447 steps, 87.1 s
  of play: from the start lamp through the street and the dungeon to the Memory Bell, the guardian beaten), made on
  `native/demo/probe_chapter1_stage1.json` (the variant); `test_chapters.cpp` and the Makefile's `chapter_tests`,
  `levels` and `chapter_record` targets. With integration B's code (a read-only copy built in my scratch folder) the same
  bot played the whole chapter: guardian, bell (Kor Atilmasi), exit, Time Bridge, the rusted teeth, the keeper, the
  summit lamp, chapter end; 16577 steps, 138.1 s, no death (digest `049cf3007d53cb78` under B's code of that hour; not
  pinned: B's code is not in this copy).
- **22:10 - 22:18** All five configurations (`make -j2 run-gcc17 run-gcc20 run-clang17 run-clang20 run-asan`, under
  nice) with the variant swapped in as chapter I for the run: everything passes but the one check that chapter I carries
  the bell's data (by design); chapter I's record replays byte for byte to `d82aca1ff0be3468` in all five. **The
  director's snapshot `fa8f613` (22:09) was taken while the variant stood in `Data/probe_feel.json`;** the working copy
  holds chapter I again (with the bell; `build.py 1 --check` passes) - the next snapshot carries the right file.
- **22:15** The director's answer on the requests (B adds the arena's height check and `breakables[].charm`): the
  arenas' data is right for it (`floor_y` is the floor under each: the street hall 0, the guardian's crown 10;
  `build.py` now refuses an arena whose `floor_y` is not the floor under its `enter_x` and home); the builder writes a
  niche's `"charm"` when a description names one (checked against gear.json: a found charm of that chapter, in a niche,
  once; a chapter's found charm must lie somewhere); chapter I has none (§8.3). Tests: 45, all pass.
- **22:20** Drafts regenerated from the chapter file and looked at. Fixed what read wrong: the street balconies hung in
  the air (house fronts added behind them: stand-ins, no collision, listed as bare places; the record's probe hash
  does not cover statics, so the record stands); the schematics' labels (a doubled crow-gap note, the keeper's notes
  over each other, the niche labels under crates; the Memory Bell and the dungeon's exit door named).
- **22:35** `content__stage1.md` written; my scratch folder deleted.

## Edits outside my files (minimal; why)

The content pass makes chapter I a combat chapter with its own strike world and moves its houses: three checks pinned
the old chapter and could not stay as they were.
- `native/demo/feel_tool.cpp` `probe-owned`: the generator owns version, demo and looks of chapter I (no longer its
  "strike": the chapter's lamps are the chapter's). The Makefile's line that calls it is unchanged (its echo still says
  "and strike").
- `native/demo/test_feel_lab.cpp` `test_probe_feel_json`: chapter I's strike world is its own (it has lamps), not zone 2;
  the "combat is off by default" check reads `probe_lab.json` (the lab's strip) instead of chapter I.
- `native/demo/test_play.cpp` `test_chapters_seams_and_townspeople`: chapter I's row checks what its houses and its
  townsperson are (assets, texts, house 0 opens the dungeon, combat on); where they stand is the builder's (tested by
  `build.py --check` and the chapter's own test).
- `native/demo/Makefile`: the chapter test target only (variables `DIGEST_CHAPTER1`, `CH1_*`; the `chapter_tests` and
  `chapter_bot` rules; three lines appended to each configuration's run; `levels` and `chapter_record`; `test: lint
  levels`).

## Requests to the integration

1. **An arena's fight should begin only when her feet are on (or near) the arena's floor.** *Being added by B (the
   director, 22:15).* Chapter I's arenas carry the right `floor_y`; nothing else is written (no `enter_y0`/`enter_y1`:
   B's default needs none). Chapter I keeps its layout (nothing walkable under either arena): now a choice, no longer a
   need.
2. **A niche's charm** (`breakables[].charm`). *Being added by B.* The builder writes it; chapter I has no found charm
   (§8.3: II, III, IV), so stage 2 uses it.
3. **The shell still draws the seam houses and the townsperson from its tables** (SunturnProbeDemo.cpp, NpcDefs) at
   chapter I's old x (55.4 / 94.0, 61.6): engineer C's switch to `strip().play.seams` / `.townsperson` must land before
   this chapter goes to the PC, or the houses stand where the street no longer is. *C's, next (the director).*
4. **After B's merge into this copy:** in `native/demo/Makefile` set `CH1_DATA := $(DATA)` and `CH1_STEM := probe_feel`,
   run `make -C native/demo chapter_record`, pin the printed digest (`DIGEST_CHAPTER1` there, `chapter1_digest` in
   `test_chapters.cpp`); `probe_chapter1_stage1.json` and the stage-1 record can then go.
