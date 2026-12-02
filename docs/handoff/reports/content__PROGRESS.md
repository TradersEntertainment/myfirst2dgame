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

---

# Stage 2a — chapters II (Kapadokya) and III (Kyoto) and their memory dungeons (started 2026-12-01, 22:50)

Brief: the director's prompt of 2026-12-01 (stage 2a). Working copy `/home/user/wt/content` (base `b9d5611`: phase 1, the
gameplay core, the effects and props, integrations A and B, content stage 1 merged). The director commits. Scratch:
the session's `scratchpad/content2a/` only.

**Stage 2a is done: the report is `content__stage2a.md`.**

**Sahip için (Türkçe):** Bölüm II (Kapadokya) ve Bölüm III (Kyoto) baştan kuruldu: ikisi de 177 m, üç kat, üç perde,
birer anı zindanı (II: Hıdır'ın Balon Odası, III: Shokei'nin Çan Odası), bekçinin arenası ve tepedeki fener. Kapadokya'nın
sıcak hava sütunu artık seni kaldırıyor (saniyede 5 m, 9,4 m'ye kadar): ilk peri bacasına ancak onunla çıkılıyor. II'nin
üçüncü perdesi Güneş Çakılması'nı (çatlak taşı kırıp yeraltı geçidine inmek), III'ünkü Yankı Kesmesi'ni (galerinin
sonundaki kapı) istiyor. Her platform hesapla kanıtlandı; bir bot iki bölümü de gerçek laboratuvarda baştan tepe fenere
kadar oynadı, kayıtlar beş derlemede birebir oynuyor. Bölüm I'e yardım şeridinin "öğret" satırları eklendi.

## Plan (22:50)

1. The builder: per-chapter names for the stand-ins (`vocab`), a far scenery layer and module `props` (the chapter's own
   ids placed again), `updrafts` owned (Kapadokya's column, retuned), `combat.teach` rows, turning gear platforms
   (`path: circle | arc`), cracked floors (Güneş Çakılması), doors opened by an ability, arena updrafts, a backing
   stand-in under roof runs; new modules: the warm gully (II), the slam descent into the underground city (II act 3),
   the echo gallery and its gate (III act 3); chapter I's output unchanged but for its teach rows.
2. reach.py: the column as a lift, turning platforms, cracked floors broken by the slam, the abilities a chapter starts
   with, doors by ability, the mantle in the optimistic model; shut checks for the column crossing and act 3.
3. `chapters/2.json`, `chapters/3.json`: 150 - 180 m, three storeys, three acts; dungeons 50 - 65 m.
4. The bot generalized (the chapter's gear and abilities at the start, the bell's ability, the column, the slam, turning
   platforms); records pinned; `test_chapters.cpp`; the Makefile's chapter targets.
5. Drafts (schematics, four frames each, contact sheets), looked at and fixed; the bare places; the report.

## Log
- **22:50 - 23:05** Read the brief, the reports and the code (the loop's data format: updrafts, cracked floors as breakables
  whose segment the loop owns, doors by ability, turning platforms, arena updrafts, teach rows; what the echo can hit:
  foes, keepers, breakables only). The gcc20 lab tools built in `native/demo/build` (2 jobs, nice).
- **23:05 - 23:15** The builder: `vocab` (each country names the generated piece a stand-in needs; chapter I keeps its
  words), the far scenery layer, module `props` and extra `foes`, `updrafts` owned, `combat.teach`, the street's frame
  range down to a passage under it; modules: the roof run from a lip with a warm column, several crows and a backing
  wall under the roofs; turning gears (`gear_turn`: circle and arc) in the dungeon's hall and gallery; arena columns;
  cracked floors; a street cellar under a cracked slab; `slam_descent` (II act 3) and `echo_gallery` (III act 3).
  `build.py 1 --check` passes after every change (chapter I's bytes unchanged).
- **23:15** reach.py: the warm column as a lift (absolute flights through it, ride strategies), turning platforms
  (sampled places joined by ride edges), cracked floors (a floor until broken; the slam edge and the way back out),
  doors by ability, the abilities a chapter starts with and the bell's gift, the mantle in the optimistic model,
  ceilings never landed on, "shut" checks from the description (a world without the column, without the slam, without
  the echo). Chapter I: 145 / 145.
- **23:20** `chapters/2.json` (Kapadokya, 177 m + a 62 m dungeon): reach 157 / 157 at the first pass after two fixes
  (a walk-off start inside a slab's wall; the vents' waypoint off its floor). Sparks 408.
- **23:25** The bot generalized (`chapter_bot.cpp`): the route's header names the gear and abilities (format 5 records
  them), the bell's gift read from the region, rides on the warm column, the slam, boarding and riding turning gears,
  walking foes on another storey ignored. Chapter II: start to the summit lamp, 160 s of play, one death (the keeper);
  its record replays byte for byte with `feel_tool`.
- **23:28** `chapters/3.json` (Kyoto, 177 m + a 60 m dungeon): reach 152 / 152 (after moving the cellar's step under its
  hole). Sparks 432. The bot: start to the summit lamp, 135 s of play, no death.
- **23:30** The generalized bot replays chapter I to its pinned record byte for byte (`6b356f0139d8d0dc`).
- **23:35** Chapter I's `combat.teach` rows (the parry in the moth square, under the crow and in the keeper's hall; the
  dash at the beetle's alley and the dash gap): its record still replays to `6b356f0139d8d0dc` (teach rows are not in a
  record's hash), so it is not re-made.
- **23:38** Drafts looked at: the gully drawn as chapter I's slate water, the passage and the cellar hanging in the sky
  card, the dungeon's title. Fixed: each chapter's `tints` for its stand-ins, the rock under the passage, the ground the
  cellar is cut into, the dungeon's name; the frames outline the warm columns.
- **23:40** `test_chapters.cpp` (chapters II and III, II's column measured: 9.438 m with it, 2.400 m without; III's gate;
  the two records), the Makefile's chapter targets, `test_play.cpp`'s two checks that pinned II and III's old data.
  Records made and pinned: II `3e63f0578093cfd9` (19253 steps, one death at the keeper), III `9f9510c9dfcfcf56`
  (16247 steps, none).
- **23:45** `tests/test_stage2a.py` (27 tests). Found by it: the far layer was skipped where a chapter has no lane
  dressing (fixed), and III's cellar step sat too high under the slab (the conservative box could not stand on it; the
  step went: she jumps out through the hole). III's record re-made on the final file: the same digest (her path never
  enters the cellar; the record's probe hash changed with the collision).
- **23:50** `make -C native/demo test JOBS=2`: all five configurations pass (the three chapter records replayed by
  `chapter_tests` and `feel_tool` in each; every older record at its digest); 72 Python tests pass.
- **23:55** `content__stage2a.md` written (the owner's lines, the chapters, the column's numbers, the reach tables, the
  economy, the records, the drafts read, the bare places, the requests).

## Requests to the integration (stage 2a)

1. `combat.buttons[].echo: true`: a button her echo presses (never Lokum's shell), so Kyoto's gate can name a gong
   (`geometry[].button`) instead of `"ability": "echo_cut"`.
2. `PlayVerb` `slam` and `echo` for `combat.teach` (II's and III's act 3).
3. The view draws cracked floors (`pk_prop_cracked_slab` while not broken) and niches.
4. The shell's shimmer for the arena's columns (`chapter().arenas[k].updrafts`), not only the chapter's.
5. III's dungeon opens from house 1 (`seam_2`): the shell takes it from `seams[].dungeon`.

---

# Stage 2b — chapters IV (Prag) and V (Kuzey), each from its own plan; then the dungeons of I - III (started 2026-12-01, about 23:55)

Brief: the director's prompt of 2026-12-02 (stage 2b) and his verdict on stages 1 and 2a (`DIRECTOR_NOTES.md` §72: "one
skeleton in three colours"). Working copy `/home/user/wt/content` (base `ed83443`). The director commits. Scratch: the
session's `scratchpad/content2b/` only. Order: IV and V completely (plans, builder, reach, bot records in five
configurations, drafts), then step 3 (the three earlier dungeons and the streets' shared sequence).

**Sahip için (Türkçe):** (her adımda güncellenir) Bölüm IV ve V kendi planlarıyla kuruldu ve sabitlendi: Prag yukarı
tırmanan bir şehir (saat meydanı, taş köprü, kaleye çıkan sokaklar), Kuzey önce donmuş limanda uzun bir geçiş, sonra deniz
fenerine tek bir yükseliş. Üçüncü adımda I - III'ün anı zindanları kendi anılarından yeniden yapıldı (dedenin atölyesi,
Hıdır'ın sıcak hava bacası, Shokei'nin çan çukuru) ve II ile III'ün sokak sırası değiştirildi; beş bölümün bot kayıtları
yeniden alınıp sabitlendi.

## The plans (written before any module was placed)

### IV — Prag, "Saatler Şehri": a city that climbs

**Shape in three acts.** *Act 1 (x 0 - 58), the square that waits for eight:* a short lane under an arch, the mill-race
whose drawbridge only Lokum can lower (his shell on the plate *holds a bridge*, not a door: I - III's plate holds a door),
then the clock square. *Act 2 (58 - 136), the bridge:* down over the Town Hall's roofs to the river bank (the Four
Neighbours' small memory room), the long stone bridge over the river with its statues, a broken span, the piers' footings
under the arches (a secret way below the deck), Marenka's stall and the forge in the bridge's middle, the Lesser Town's
bridge tower, the Clockmaker's House (its memory dungeon) and the moat below the castle that only its Time Bridge spans.
*Act 3 (136 - 178), up to the castle:* narrow alleys climbing in terraces (each step a jump; an elder beetle on the steps,
crows over them), the castle's hour gate at the top that turns only for 05:17 Ağır Çekim (the slow parry), Çark Ustası in
the castle court among the stopped wheels' teeth, and the castle clock's great wheel that lifts her to the summit lamp.
The chapter ends 13 m higher than it began (I - III end on a 12 m tower over a flat street).

**Signature set piece: the Orloj's procession.** The astronomical clock on the Town Hall tower: its figures walk along
their track on the tower's face (two moving platforms, one low, one high, out of step) and carry her up to the tower's
gallery; the dial's ring turns (a turning platform) and lifts her to the clock's top, where the bell niche holds Son Nefes
Çanı. The square's moths hunt its two lit lamps, one on the floor and one on the gallery: the second fight happens on
the moving figures.

**How the storeys are used.** Act 1: the square (1), the figures and the gallery (2), the clock's top (3). Act 2: the
roofs going down (2), the bridge deck (1), the statues' plinths (2), and *under* the deck the piers' footings (a storey
below the street, with the storey-1 niche). Act 3: the street itself rises (terraces 1.8 m apart), the court is 7.2 m up,
the summit 13.4 m.

**Where it breathes and where it presses.** Presses in the square (fights at the lamps, on the moving figures); breathes
on the bridge (long, level, the river's width, two crows on the statues, the stall, no fight within 8 m of Marenka);
presses again up the alleys (fights on the steps, elders, the gate), the court (the keeper), then the slow ride up.

**Lamps** every 21 - 32 m: the start (lit 18:36), the square (checkpoint), the Town Hall roof, the bridge gate, the
forge on the bridge, the alleys' foot, before the court, the summit. **Hours:** the lamplighter's lamps 18:36; her foes
carry **19:59** (the minute before the clock strikes eight and its figures walk: the neighbours' evening that never
came); the minute lamp takes 19:50 - 20:00 (a foe's hour on a capped staff lights it). Lokum's candle keeps 18:30.

**The dungeon: the Clockmaker's works (a descent).** She enters at the top, in the dial room: the plate door into the
works, the first fight, then *down*: a turning wheel carries her from the top floor to the escapement gallery (the drop
is deeper than the body allows: only the ride takes her down), the pogo chain over the weight's shaft, the elder, the
**pendulum** she rides across the pit, the striking train's steps to the bottom, the guardian's arena (entered from the
east), the hour bell (the Memory Bell: 05:17 Ağır Çekim) and the door out. A Z-shaped descent (I - III climb a stack).

### V — Kuzey, "Son Fener": a crossing, then one ascent

**Shape in three acts.** *Act 1 (x 0 - 42), the quay:* a quiet quay at night (snow, the start lamp), down onto the
harbour ice (floes and black leads of open water; moths at a fisherman's lantern by an ice hole), the boathouse quay (the
Fjord Boathouse's small memory room) where Lokum on the plate lowers **a gangway** up the side of the first ship's hull
(the plate holds a ramp: IV's holds a level span, I - III's a door). *Act 2 (42 - 126), the frozen fleet:* three ships
held in the ice are the way across: decks, a yard, the great ship's crow's nest, a line of lanterns between two masts
(the pogo chain) over the widest lead while the crows dive, the last boat's stern down to the shore, Signe's house (the
forge; her Lens Room is the memory dungeon) and the strait the Time Bridge spans to the lighthouse point. *Act 3 (126 -
178), the lighthouse:* the point's shelf (cracked ice over a sunken boat: the slam finds its niche), then the lighthouse
itself as one vertical: the clockwork weight lifts her up its tube, landings with moths at the stair lamps, the gate at
the top that opens only to Gündöndü Mührü, the gallery under the aurora with the fog bell (it tolls every 6 s in the last
phase), Gündöndü'nün Gölgesi in three phases, and the great lamp right above.

**Signature set piece: the frozen fleet** (ice → hull → deck → yard → lantern line → the next deck): she goes *up and
over* the ships, never roof to roof at one height.

**How the storeys are used.** The ice (1.4 m below the quays) and the quays (1); the decks (2, 4.4 - 5.2 m); the yards
and the crow's nest (3, 8 - 10.6 m); act 3 rises to 12.4 m (the gallery) and 14.2 m (the lamp).

**Where it breathes and where it presses.** Breathes at the start (the empty quay) and at Signe's house; presses on the
ice (open water, moths) and over the fleet (crows over the lantern line); act 3 is one pressing ascent to the last
fight, then the light.

**Lamps** every 23 - 34 m; the lantern by the ice hole is a lit ground lamp the moths hunt. **Hours:** Signe's lamps
**20:00** ("every evening at eight I light my lantern"); her foes carry **23:40** (the night the light did not turn,
forty years ago); the late lamp takes 23:30 - 23:50.

**The dungeon: Signe's Lens Room, forty years ago (a loop).** East along the lower gallery (the oil store's door Lokum
holds on its plate, the first fight), up the weight's shaft on the clockwork weight (a lift), then back west along the
upper gallery over the lens: the spare lamps hanging over the shaft (the pogo chain), the elder, the turning lens she
rides across its well, the guardian's arena, the lens room's bell (Gündöndü Mührü) and the door out. A U-shaped loop.

### What the five chapters will not share (the check against §72)

| | I Saatli | II Kapadokya | III Kyoto | IV Prag | V Kuzey |
|---|---|---|---|---|---|
| the plate holds | a door (38 - 48) | a door (34 - 43) | a door (38 - 47) | a drawbridge (10 - 24) | a gangway up a hull (30 - 42) |
| the way up in act 1 | stair at 48 | stair at 43 | stair at 47 | the clock's moving figures at 34 - 52 | the gangway at 38 |
| act 2's crossing | roofs 73 - 100 | chimneys 66 - 98 | temple roofs 70 - 96 | the stone bridge 78 - 118 (and under it) | three ships 42 - 98 |
| act 3 | the teeth 134 - 150, arena at 0 m, tower | the slam 129 - 149, arena at 0 m, tower | the gallery 133 - 149, arena at 0 m, tower | alleys rising 136 - 152, arena at 7.2 m, a wheel to 13.4 m | the lighthouse 140 - 178: a lift, the arena at 12.4 m, the lamp |
| dungeon | stack, up | stack, up | stack, up | a descent (Z), the pendulum | a loop (U), the lift and the turning lens |

(Step 3 then rebuilds I - III's dungeons and breaks their shared street sequence.)

## Log (stage 2b; times corrected at 01:35 from the files' own clock - the first draft of this log ran about
50 minutes ahead; "≈" marks a time read from the order of the files)

- **≈ 23:55** Read the brief, the reports, the design (§3 - §17), the integration's data format, the code (st_play: plates
  hold doors *and* bridges, doors by ability, line / circle / arc platforms; st_combat: the slow parry slows foes,
  projectiles and the keeper only; st_boss: an arena entered from the east when its enter_x lies near x1; st_lokum: he
  hides when lost and is placed behind her at her next stop). gcc20 lab tools built; the baseline chapter tests green.
- **≈ 00:10** The two plans above written. **At 00:15 the machine restarted** (the director committed the copy as
  `fd27af2` at 00:18); work resumed from the files at about 00:20.
- **≈ 00:22** Ruling 36 (engineer C, via the director): the curly apostrophe U+2019 replaced by `'` in the kept subtitles
  of `probe_feel.json` (1), `probe_chapter2.json` (2), `probe_chapter3.json` (2), the old `probe_chapter4.json` /
  `probe_chapter5.json` (11 / 7: seams, townsperson, subtitles; IV and V are rebuilt anyway) and the stage-1 variant
  `native/demo/probe_chapter1_stage1.json` (1). The subtitles are kept members (the builder keeps their bytes, so the
  edit stays); no text enters a chapter's hash: `build.py 1 / 2 / 3 --check` pass and the three records replay to
  their pinned digests unchanged (nothing to re-pin). `probe_combat_lab.json` still has one (engineer B's file: not
  mine to edit; noted for the integration).
- **≈ 00:30** The builder's stage 2b part: `tools/levels/modules_b.py` (a place described by its parts: `set_piece`,
  `terraces`, `ship`, `dungeon_room`; floors, blocks, ledges, slopes, water, arches, moving platforms on a line / circle /
  arc, Lokum's plates holding doors *or bridges*, gates by ability, lamps, kit, loot, a keeper's or guardian's arena with
  `requires` and walls over its gates, the Memory Bell, the dungeon's entry and exit, stand-ins, the route), registered in
  `modules.MODULES`; `geom.TINT` gained the new stand-ins' colours; `build.py` refuses player text with a glyph outside
  ruling 36's set (`check_glyphs`). reach.py: a bridge held by a plate is there once the plate is held; a "needs it"
  proof may take the moving platforms away (`"platforms": false`); a long lift is sampled every 2 m (she may step off
  where it passes a ledge, as for the turning gears).
- **≈ 00:40** `chapters/4.json` (Prag) and `chapters/5.json` (Kuzey) on their plans. reach.py IV 142 / 142 at the first
  full run; V found my mistakes: a pocket under each ship's castle (the deck ran under it: a dead end) - `ship` now lays
  no deck under a castle; a slope's record at its top height (now its middle); the walk's floor under the lantern's plinth.
  Six "needs it" proofs (the drawbridge, the clock's figures, the hour gate, the great wheel; the gangway, the hoist, the
  keepers' gate) and three in the dungeons (IV's wheel down and pendulum, V's weight) all hold.
- **≈ 00:45** The bot (`chapter_bot.cpp`): a plate holds bridges too (it waits for the bridge to be *there*); `ride:<id>`
  boards a moving platform from a floor or from another platform (the procession: the low figure, then the high one);
  lifts on a line are ridden like the turning gears (chapters IV on). First runs: IV stopped at the striking train (a
  waypoint asked for a drop the void cut forbids: the route now goes by the step), V at the shore and at my ladder (two
  rungs stacked one over the other: no way down; staggered now). Then **both chapters played start to summit lamp, through
  the dungeon and its bell, no death** (IV 13676 steps, V 19714).
- **≈ 00:55** Looking at the five chapters' skeleton points side by side (the plate, the first rise, the townsperson, the
  dungeon's house, the arena, the end): IV's forge still stood where I - III's do (x 108). Marenka is one of the Four
  Neighbours: she now stands at their room's door on the river bank (x 79.6) with the forge's lamp; the bridge is 4 m
  shorter. Remaining coincidences, by the brief's structure: the dungeon's house before act 3 (x 116 - 122 in all five),
  the arena about x 151 - 154 (but at 0, 0, 0, 7.2 and 12 m), the summit at the end.
- **01:04** IV's record re-made: the bot found a camping spot - **the stopped wheels' teeth I had put in Cark Ustasi's
  arena (two ledges 3.2 m up) were out of the keeper's reach: it waited there for ever.** A design fault a player would
  find too: the ledges are gone (the wheels stay on the hall's back wall). Records: **IV `f5e97f5a8a5e494f`** (13014
  steps, 108.5 s, no death), **V `3cb6f4c0d5c33052`** (19714 steps, 164.3 s, no death); `chapter_records_b` in the Makefile,
  the replays in each configuration's run, `test_chapters.cpp` (chapter4/5, their ways, their records: 15 tests, 189
  checks), `test_play.cpp` (IV and V as built). Keeper fights in the records (the bot plans on copies of the lab, so it is
  far better than a person): I 22 s, II 50 s (one death), III 45 s, IV 21 s, V 63 s.
- **≈ 01:08** The skeleton check (`tests/test_stage2b.py test_their_own_shapes`: the plate, the first rise, the townsperson,
  the dungeon's house, the arena with its floor, the end; two chapters may share at most two of the six within 6 m) caught
  **V sharing four points with II and three with III** (its plate at 35, its first rise at 48.6, Signe at 104, the Lens
  Room at 117). V re-paced: a long, low act 1 on the ice (four floes, three leads, the fishing lantern, rust beetles on
  the far floe, lamp_1 on the ice), the boathouse's plate at x 50 and the gangway up at 61; the fleet 60 - 111; Signe and
  the forge at 117 (past the fleet); the Lens Room at 130; act 3 compressed into 141 - 178 (the shelf and its sunken boat,
  the hoist, the keepers' gate, the walk, the lamp). V's skeleton now shares no point with any other chapter; IV shares
  one (its dungeon's house at 122, as I and III).
- **01:13** A zero-length floor (the Lens Room's chasm ended at the module's end) was ignored by the lab with a warning:
  `build.py` now refuses a zero-length segment (`check_segments`); the chasm narrowed by 0.4 m. Records re-made and
  pinned: **V `31fdb1f35b0c368f`** (20913 steps, 174.3 s, no death).
- **01:18** Drafts looked at (`previews/levels/ch4_*`, `ch5_*`: two schematics, ten / twelve frames and a contact sheet
  each) and fixed where they read wrong: IV's pendulum frame showed the bob only where it starts (she floated): the frames
  now draw every moving platform's path and a pendulum's rod; the pit round the pendulum was bare wall: four more of the
  works' wheels; V's lantern line hung under a rope that crossed the air she bounces through: the rope is behind her plane
  now; the widest lead showed empty air under the lanterns: the frozen harbour beyond (farther ships, two masts) stands
  behind it; the hoist's ledge was the cliff's own grey: snow on it; the hoist ran up a gap that showed the sky: the
  cleft's rock behind it; the last arena had a 6 m wall where the open walk under the sky belongs: a low railing and the
  keepers' cottage behind. The bare places' table names each stand-in's module (it used the first word of its name).
- **01:19** `make -C native/demo test JOBS=2` started (all five configurations, the levels' Python suite).
- **01:28** **All five configurations green** (gcc17, gcc20, clang17, clang20, asan; the levels' Python suite 98 OK; IV
  and V replay byte for byte to `f5e97f5a8a5e494f` / `31fdb1f35b0c368f` in each). **IV and V are done and pinned.**
- **01:32** Step 3 begun: the three earlier dungeons drawn from their memories, each as a `dungeon_room` with its own
  layout (the old hall / gallery / crown modules shared one plan): **I, Dedenin Atölyesi** - a diagonal climb through the
  workshop's clutter (the floor with the workbench and the lathe, the shelves of clocks as steps, the great movement's
  wheel turning her up to the high shelves, the hanging work lamps as the pogo chain, the loft with the guardian, the bell
  and the door); **II, Hıdır's balloon room** - a shaft of warm air (the burner's column lifts her from the sewing floor
  to the east gallery, the winch wheel to the east crown, the sandbags over the shaft back west, the west crown with the
  guardian, the bell and the door over the entry); **III, Shokei's bell room** - an arch over the bell pit (the west
  floor, the bell wheel up to the west beam, the swinging bell across the pit, the small bells to the east beam, the
  ringers' steps down, the guardian on the bell floor entered from the east, the bell and the door at the pit's edge).
  The parts engine gained warm columns. Sparks I 371, II 400, III 414. reach.py running.
- **01:40** **The machine restarted again** (the director committed the copy as `68ff467` at 01:42). The files I was
  editing are whole (the five descriptions parse, the builder's modules compile, this log ends where I left it); the
  scratch folder survived. The second reach.py run had finished: III 152 / 152 (its three "needs it" proofs: the bell
  wheel, the swinging bell, the small bells' pogo chain), I 146 / 147 (a lamp's waypoint off the loft's edge), II 154 /
  155 (the warm air's ride to the east gallery, conservatively). The six other dungeon proofs hold.
- **≈ 01:47** The three dungeons reach-proved: **I 147 / 147, II 155 / 155, III 152 / 152**, with eight new "needs it"
  proofs (I: the great movement, the work lamps' pogo chain; II: the warm air, the winch wheel, the sandbags' pogo chain;
  III: the bell wheel, the swinging bell, the small bells' pogo chain; reach.py's proofs can take the bulbs away now).
  Fixes on the way: I's floor ran under its benches (pieces no one could stand on: split round them); I's loft was a
  plain jump from the top shelf (moved 1.6 m: the work lamps are the way); II's crowns were in reach of the column's top
  and of the gallery (the column now tops at 8.4 m, the gallery 6 m, the east crown over all of it). **reach.py fault
  found**: a flight from an open floor was judged by its path *without* the column (it met nothing, so it was never
  flown): near a column every flight is flown now (a unit test holds it).
- **≈ 01:50** **The street skeleton of I - III broken** (they shared all six skeleton points; the check now holds every
  pair): **II** - the tunnel at the valley's mouth, the steps up at once, the cave balconies, down to the dovecote square
  and the stone door (the plate at 61), Hidir's square *before* the gully (the townsperson at 74), the chimneys, the
  balloon room, then the church *first* (the keeper at 132) and the rock after it, the last chimney climbed from its east
  foot to a 10 m top; **III** - the stair up at once (the first rise at 17), the verandas and the roofs, down to the
  lantern court and the sliding gate (the plate at 79), Shokei's court (92), the bell room (102), the storehouse, the bell
  court *first* (the keeper at 124), then the corridor of gates, the gallery and its echo gate, the pagoda. Pairs now
  share at most two of the six points (I/II: the townsperson's and the house's x; II/IV: the first rise and the
  townsperson; I/III, I/IV, IV/V one; the rest none). reach.py II 153 / 153, III 152 / 152. The bot's chapter gate
  removed (every chapter rides a lift on a line). Probes written; the records next.
- **01:56** Records re-made on the final probes (the bot played each from the start lamp through its dungeon and bell to
  the summit lamp on the first try): **I `f0aec0be1b0e640f`** (14924 steps, 124.4 s, no death), **II `42db39833827db33`**
  (19278 steps, 160.7 s, two deaths, both in Kizil Ruzgar's fight: the old record had one), **III `ac0a40b76fa32f3c`**
  (17344 steps, 144.5 s, no death); pinned in the Makefile and `test_chapters.cpp`. Drafts looked at and fixed where
  they read wrong: II's room was empty in its east third (it ends after the winch now, 54 m, with the spare baskets by
  the wall); I's floor under the high shelves and the loft was bare (the long bench of mended clocks, the clock cases
  under the loft, the pendulums under the work lamps, the loft's shelves); III's air over the west floor was empty (two
  hanging bells) and its hanging bells asked for the striker's clockwork (now "a bronze bell hanging from the beams").
  Tests moved with the content: the dungeons' storeys (0 / 2 - 8 / 8+ instead of 0 / 5 / 10), II's two columns (Python,
  `test_chapters.cpp`, `test_play.cpp`), the summit gate's height (II's chimney tops at 10 m), the arena floor check's
  wrong floor (the workshop's floor now lies under the loft). gcc20: chapters 15 / 190, play 20 / 179 pass.
  `make -C native/demo test JOBS=2` started (five configurations).
- **02:04** II's final order (≈ 01:52: Hidir's square before the gully, the steps right after the tunnel) leaves every pair
  of the five chapters sharing **at most one** skeleton point (I/II the house, I/III the end, I/IV the house, II/IV the
  townsperson, IV/V the end; the rest none). The levels' Python suite: 102 tests OK (the step-3 tests: each dungeon its
  own room and shape, its machine and pogo chain proved needed, the column over an open floor). The report written:
  `content__stage2b.md`.
- **02:07** **All five configurations green** with step 3 (gcc17, gcc20, clang17, clang20, asan; the levels' suite 102
  OK): the five records replay byte for byte in each (I `f0aec0be1b0e640f`, II `42db39833827db33`, III `ac0a40b76fa32f3c`,
  IV `f5e97f5a8a5e494f`, V `31fdb1f35b0c368f`). **Stage 2b done** (IV and V, then step 3 complete). Scratch deleted,
  `make -C native/demo clean`.

## Requests to the integration (stage 2b)

Stage 2a's still open: the echo-struck gong, help verbs for the slam and the echo, the view drawing cracked floors and
niches. New:

1. **The slow parry and the platforms**: IV's hour gate is a door that opens for good once she owns Ağır Çekim; the
   slow does not reach the clock city's moving parts (it slows foes, projectiles and the keeper only). A gate that answers
   the slow (a wheel it slows enough to pass) would make IV's act 3 its own; it needs the slow to reach platforms.
2. **The view should draw an arc platform's rod** (IV's pendulum, III's swinging bell): the platform is drawn, its rod is
   not.
3. **Teach verbs** for the slow parry and the seal.
4. **A hazard under a warm column** (II's burner grate is decoration until the bot and the help handle it).
5. `probe_combat_lab.json` still has one curly apostrophe (engineer B's file).
