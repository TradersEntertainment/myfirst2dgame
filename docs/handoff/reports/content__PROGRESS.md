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
