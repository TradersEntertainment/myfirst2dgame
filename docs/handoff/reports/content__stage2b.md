# The rework's content — stage 2b report (chapters IV Prag and V Kuzey; step 3: the dungeons of I - III and their streets)

2026-12-02. Working copy `/home/user/wt/content` (base `ed83443`; the director's commits `fd27af2`, `935f411`, `a548320`,
`68ff467` along the way; the machine restarted twice, at 00:15 and 01:40, and nothing was lost). The log, step by step,
is `content__PROGRESS.md` (stage 2b section). Brief: the director's stage 2b prompt and his verdict on stages 1 and 2a
(`DIRECTOR_NOTES.md` §72: "one skeleton in three colours").

## Sahip için (Türkçe)

**Bölüm IV — Prag.** Prag artık yukarı tırmanan bir şehir: saat meydanında yürüyen figürler seni kulenin galerisine
taşıyor, uzun taş köprüyü geçip kaleye basamak basamak çıkan sokaklara varıyorsun.
Saatçinin evindeki anı zindanı aşağı iniyor: dönen çark, sarkaç ve en dipte muhafız; çan sana Ağır Çekim'i veriyor ve
kalenin saat kapısı yalnızca onunla açılıyor, sonra büyük saat çarkı seni zirve lambasına kaldırıyor.
Bot bölümü baştan zirve lambasına kadar hiç ölmeden oynadı (108 saniye); kayıt beş derlemede aynı, sabitlendi.

**Bölüm V — Kuzey.** Kuzey önce donmuş limanda uzun, alçak bir geçiş: buz kütleleri, kara su yarıkları, buzda tutsak üç
gemi, iki direk arasındaki fenerlerden sekerek geçiş.
Sonra tek bir yükseliş: deniz fenerinin vinciyle uçurumun tepesine, Gündöndü Mührü'yle açılan bekçi kapısına ve son
bekçiye; Signe'nin mercek odası (anı zindanı) bir döngü, girdiğin kapının yanından çıkıyorsun.
Bot bölümü hiç ölmeden oynadı (174 saniye); kayıt sabitlendi.

**Bölüm I — Saatli (üçüncü adım).** Dedenin Atölyesi artık kendi yeri: tezgâhlar, saat rafları; büyük saat çarkı seni
yüksek raflara taşıyor, asılı iş lambalarından sekerek çatı katına çıkıyorsun.
Muhafız, Anı Çanı ve çıkış kapısı çatı katında; sokak bilerek aynı bırakıldı (öbür bölümler onun sırasından ayrıldı).
Bot hiç ölmeden oynadı (124 saniye); kayıt yeniden alınıp sabitlendi.

**Bölüm II — Kapadokya (üçüncü adım).** Hıdır'ın balon odası artık bir sıcak hava bacası: brülörün havası seni galeriye
kaldırıyor, vinç çarkı tepeye, kum torbalarından sekerek bacanın üstünden geri dönüyorsun; çıkış kapısı girişin üstünde.
Sokak yeniden dizildi: tünel ve merdiven başta, güvercinlik meydanı ve taş kapı sonra, Hıdır'ın meydanı vadiden önce,
kilise (Kızıl Rüzgâr) kayadan önce, son peribacası 10 metre.
Bot bitirdi ama Kızıl Rüzgâr dövüşünde iki kez öldü (161 saniye; eski kayıtta bir kez); kayıt yeniden sabitlendi.

**Bölüm III — Kyoto (üçüncü adım).** Shokei'nin çan odası artık çan çukurunun üstünde bir kemer: çan çarkı yukarı, sallanan
çan çukurun üstünden, küçük çanlardan sekme, zilcilerin basamaklarından aşağı; muhafız çan zemininde.
Sokak yeniden dizildi: merdiven hemen başta, çatılar sonra fener avlusu ve sürgülü kapı; çan avlusu (Çan Gölgesi) kapılar
koridorundan ve yankı galerisinden önce.
Bot hiç ölmeden oynadı (145 saniye); kayıt yeniden sabitlendi.

## What was done

1. **IV and V built from their own plans** (the plans: `content__PROGRESS.md`, "The plans"; summarised below), with a new
   part of the builder that describes a place by its parts instead of choosing among a few templates
   (`tools/levels/modules_b.py`: `set_piece`, `terraces`, `ship`, `dungeon_room`). Reach-proved, played by the bot from the
   start lamp through the dungeon and its bell to the summit lamp, pinned, green in all five configurations (01:28).
2. **Step 3, the three earlier dungeons**, each rebuilt from its memory as a `dungeon_room` of its own (the old
   hall / gallery / crown stack is no longer used by any chapter).
3. **Step 3, the street skeleton of I - III broken**: II and III re-sequenced (I kept as the reference); the skeleton check
   now holds every pair of the five chapters.
4. **Ruling 36**: the curly apostrophe replaced by `'` in chapters I - V's data (only `probe_combat_lab.json` keeps one: not
   my file).
5. Everything re-pinned: the five chapter records, the tests that pinned the old shapes.

## The plans, as built

**IV — Prag, "Saatler Şehri": a city that climbs** (178 m; dungeon 60 m). Act 1: the lane, the mill-race whose
**drawbridge** Lokum lowers from his plate (the plate holds a bridge, not a door), the Orloj square: the clock's two
figures walking their track (moving platforms) carry her to the gallery, the dial's ring turns her to the clock's top and
its niche (**Son Nefes Çanı**, the found charm). Act 2: down over the Town Hall's roofs to the river bank (the Four
Neighbours' small room; **Marenka and the forge** at x 80), the long stone bridge (statues, a fallen arch, the piers'
footings below with the storey-1 niche), the Clockmaker's House. Act 3: the alleys climbing in terraces, the castle's
**hour gate that opens to 05:17 Ağır Çekim** (the slow parry), Çark Ustası's arena 7.2 m up, **the great wheel** to the
summit lamp at 13 m. Dungeon, **the Clockmaker's works, a descent (Z)**: the dial room's plate door, a turning wheel down
(the drop is deeper than the body allows), the weight shaft's pogo chain, the elder, **the pendulum** across the pit, the
striking train's steps to the bottom, the guardian entered from the east, the hour bell, the door.

**V — Kuzey, "Son Fener": a crossing, then one ascent** (178 m; dungeon 60 m). Act 1, long and low on the harbour ice:
floes and black leads, the fisherman's lantern (a lit ground lamp the moths hunt), rust beetles on the far floe; the
boathouse's plate lowers **a gangway** up the first hull (the plate holds a ramp). Act 2, **the frozen fleet**: three ships
as the way across (decks, a yard, the crow's nest, the lantern line between two masts as the pogo chain over the widest
lead, crows), the last stern down to the shore, **Signe and the forge** at x 117, the Lens Room. Act 3: the point's shelf
(a sunken boat under cracked ice: the slam's niche), the lighthouse's **hoist** up the cleft, **the keepers' gate that opens
to Gündöndü Mührü** (the arena requires it), Gündöndü'nün Gölgesi on the walk 12 m up, the great lamp above. Dungeon,
**Signe's Lens Room, a loop (U)**: the lower gallery and the oil store's plate door, the clockwork weight up its shaft, the
spare lamps' pogo chain, the elder, **the turning lens** across its well, the guardian, the bell, the door beside the entry.

**Step 3, the dungeons** (each with its own machine and a pogo chain, each "needed" by a proof):

| | the memory | its shape | its machine | its pogo chain | guardian | bell, door |
|---|---|---|---|---|---|---|
| I Dedenin Atölyesi (65 m) | benches, shelves of clocks, the great movement | **a diagonal climb** west-low to east-high | the great movement's wheel (circle) to the high shelves | the hanging work lamps to the loft | on the loft (10.4 m), entered from the west | the loft's east end |
| II Hıdır's balloon room (54 m) | a shaft of warm air, rising baskets | **a vertical loop**: up the shaft, back over it | the burner's warm column (to 8.4 m), the winch wheel | the sandbags over the shaft | on the west crown (11.2 m), entered from the east | over the entry |
| III Shokei's bell room (60 m) | a belfry of hanging bells | **an arch over the bell pit** | the bell wheel up, the swinging bell (arc) across | the small bells | on the bell floor (0 m), entered from the east | at the pit's edge, mid-room |
| IV the Clockmaker's works | the works behind the dial | a descent (Z) | a wheel down, the pendulum | the weight shaft | at the bottom, from the east | the bottom |
| V Signe's Lens Room | the lens and its clockwork | a loop (U) | the weight lift, the turning lens | the spare lamps | upper gallery | beside the entry |

**Step 3, the streets.** The six skeleton points the check compares (Lokum's plate, the first rise, the townsperson, the
dungeon's house, the arena with its floor, the end with its height):

| | plate | first rise | townsperson | house | arena (x, floor) | end (x, y) | sequence |
|---|---|---|---|---|---|---|---|
| I Saatli | 43 | 55.4 | 108.5 | 119.6 | 151.9, 0 | 176.9, 14.2 | square, alley, door, stair, balconies, roofs, forge, house, the teeth, keeper, tower |
| II Kapadokya | 61.4 | 24.7 | 74 | 116.2 | 131.7, 0 | 175.4, 12.2 | tunnel, steps, caves, square, stone door, **forge**, chimneys, house, **keeper**, rock, chimney |
| III Kyoto | 79.4 | 16.7 | 92.6 | 102.2 | 123.7, 0 | 175.4, 14.2 | stair, verandas, roofs, court, gate, forge, house, store, **keeper**, torii, gallery, pagoda |
| IV Prag | 12.2 | 40.8 | 79.6 | 122.4 | 154, 7.2 | 176.8, 15.2 | lane, drawbridge, Orloj, roofs, bank (forge), bridge, house, alleys, hour gate, keeper, wheel |
| V Kuzey | 50 | 62.6 | 116.8 | 129.8 | 156.4, 12 | 175, 15.4 | quay, ice, gangway, three ships, forge, house, shelf, hoist, keepers' gate, keeper, lamp |

Before step 3, I, II and III shared all six points. Now no two chapters share more than one (within 6 m; the arena and
the end also within 1 m of height): I/II the house's x, I/III the end, I/IV the house, II/IV the townsperson, IV/V the
end; II/III, II/V, III/IV, III/V and I/V nothing (`tests/test_stage2b.py test_their_own_shapes` holds every pair to at
most two).
The order changed where it was most obvious: no other chapter opens with I's square → beetle → plate → stair; II and III
meet their keeper right after the dungeon and do their act-3 trial after it (the rock and its slam; the gates and the
echo gallery); II reaches Hıdır's square before the gully (no more "roofs → forge → house" at I's distances); II's last
chimney is 10 m (the others' summits 12 - 15.4 m).

## Reachability (reach.py, the conservative model for "she can", the optimistic one for "she cannot")

| chapter | checks | critical path | platforms | niches | lamps | crates | bulbs | needs-it proofs |
|---|---|---|---|---|---|---|---|---|
| I | **148 / 148** | 41 | 45 | 4 | 12 | 30 | 9 | 2 (+1 shut before the bell) |
| II | **153 / 153** | 44 | 42 | 4 | 13 | 29 | 10 | 5 (+1) |
| III | **152 / 152** | 43 | 45 | 4 | 12 | 30 | 9 | 4 (+1) |
| IV | **144 / 144** | 46 | 40 | 4 | 13 | 26 | 4 | 6 (+1) |
| V | **145 / 145** | 42 | 41 | 4 | 13 | 28 | 8 | 4 (+1) |

The "needs it" proofs (nothing gets there in the optimistic model, with the springboard, without it): IV — across the
mill-race without the drawbridge; the Town Hall's roof without the clock's figures; past the hour gate without Ağır
Çekim; the summit without the great wheel; down from the dial room without the wheel; across the works' pit without the
pendulum. V — the first deck without the gangway; the cliff top without the hoist; past the keepers' gate without the
seal; up the lens room's shaft without the weight. I — the workshop's high shelves without the great movement; the loft
without the work lamps. II — the first fairy chimney without the warm column; past the rock without the slam; the
balloon room's gallery without the warm air; its east crown without the winch; its west crown without the sandbags.
III — past the gallery's gate without the echo; the bell room's west beam without the bell wheel; across the bell pit
without the swinging bell; the east beam without the small bells. Plus each chapter's "shut before the bell" (only the
Time Bridge crosses its chasm). The full tables: `python3 tools/levels/reach.py <1..5>`.

reach.py grew in stage 2b: a bridge a plate holds; a world without the moving platforms or without the pogo bulbs (for
the proofs); a long lift sampled every 2 m; and **a fault fixed**: a flight from an open floor near a warm column was
judged by its path without the column, met nothing and was never flown (II's balloon room showed it); near a column every
flight is flown now (`tests/test_stage2b.py TestReachColumnOnOpenFloor`).

## Sparks (350 - 450 each)

I **374**, II **400**, III **414**, IV **376**, V **394** (`build.py <n> --report` gives each breakdown: foes, elders,
crates, niches, the pogo bulbs' first bounce, the guardian, the keeper).

## Records (the bot, `native/demo/chapter_bot.cpp`; format 5; five configurations replay them byte for byte)

| chapter | digest | steps (play) | deaths | its keeper fight (the bot plans on copies of the lab: not a balance signal) |
|---|---|---|---|---|
| I | `f0aec0be1b0e640f` | 14924 (124.4 s) | 0 | 21 s |
| II | `42db39833827db33` | 19278 (160.7 s) | 2 | 68 s, both deaths there (stage 2a's record: 50 s, one death) |
| III | `ac0a40b76fa32f3c` | 17344 (144.5 s) | 0 | 45 s |
| IV | `f5e97f5a8a5e494f` | 13014 (108.5 s) | 0 | 21 s |
| V | `31fdb1f35b0c368f` | 20913 (174.3 s) | 0 | 63 s |

Pinned in `native/demo/Makefile` (`DIGEST_CHAPTER1` - `5`) and `native/demo/test_chapters.cpp`. Make targets:
`chapter_record` (I), `chapter_records` (II, III), `chapter_records_b` (IV, V). The bot rides lifts on a line in every
chapter now (the stage-2b gate that kept I - III's old records is gone with them). One thing the records show that a
person would also find: in IV's first record the bot camped on two stopped-wheel ledges I had put in Çark Ustası's arena,
out of the keeper's reach: the ledges are gone.

## Drafts (`previews/levels/`), and how I read them

Each chapter: two schematics (`ch<n>_schematic_street.png`, `_dungeon.png`), frames at the camera's 19 m and a contact
sheet (the density check). I looked at each; what read wrong was fixed before the records were made:

- **IV** (`ch4_*`: start, procession, clocktop, fallen_arch, alleys, arena, summit, dungeon_wheel, dungeon_pendulum,
  dungeon_arena). Reads as a city climbing: the procession frame shows the two figures out of step under the gallery,
  the alleys step up frame by frame, the summit sits over the wheel. Fixed: the pendulum showed only where it starts (she
  floated): frames now draw every moving platform's path and a pendulum's rod; the pit round the pendulum was bare wall
  (four more wheels).
- **V** (`ch5_*`: start, ice, gangway, fleet, lanterns, forge, hoist, arena, summit, dungeon_weight, dungeon_lens,
  dungeon_arena). The ice frame is low and wide, the fleet frames climb over hulls, the hoist frame is the one vertical.
  Fixed: the lantern line's rope crossed the air she bounces through (now behind her plane); the widest lead's lower half
  was empty (the far harbour, two masts); the hoist's ledge was the cliff's grey (snow), its cleft showed sky (rock); the
  last arena had a 6 m wall where the open walk belongs (a low railing, the keepers' cottage).
- **I** (`ch1_frame_dungeon_benches`, `_movement`, `_lamps`, `_loft`, `_under_the_loft`; the street's frames are
  stage 1's). The movement frame is the room's picture: the wheel's platform beside the shelf she stands on. Fixed: the
  floor ran under the benches (pieces nobody could stand on); the floor under the high shelves and the loft was bare
  (the long bench of mended clocks, the clock cases); the air under the work lamps was empty (the tall clocks' pendulums);
  the loft was a bare slab (its shelves of finished clocks).
- **II** (`ch2_frame_start`, `steps`, `caves`, `square`, `stonedoor`, `forge`, `column`, `passage`, `arena`, `rock`,
  `summit`, `dungeon_shaft`, `dungeon_gallery`, `dungeon_crown`, `dungeon_sandbags`, `dungeon_arena`). The shaft frame shows
  the burner, the shaft and the gallery's edge above; the crown frame the winch below her. Fixed: the room's east third
  was empty (the room ends after the winch: 54 m, the spare baskets by the wall).
- **III** (`ch3_frame_start`, `stair`, `roofs`, `court`, `gate`, `forge`, `cellar`, `arena`, `torii`, `gallery`, `summit`,
  `dungeon_wheel`, `dungeon_swing`, `dungeon_bells`, `dungeon_arena`). The swing frame reads as the room: the bell on its
  rod over the great bronze bell in the pit, the beams either side. Fixed: the air over the west floor was empty (two
  hanging bells); the hanging bells asked for "the striker's clockwork" (now their own piece).

The contact sheets still show stretches where only the backdrop card stands behind her (II at x 42, between the caves and
the square; the dungeons' upper air): backgrounds are paintings (`DIRECTION_V2.md` §4.6d), the cards are not drawn in the
drafts.

## Bare places (every shape built by code is a stand-in; DIRECTOR_NOTES §54)

`python3 tools/levels/build.py <n> --bare` prints each chapter's table (the generated piece each stand-in needs, its x
ranges, storey, modules). In short, what IV and V need from Tripo that no chapter had: **IV** the Orloj (tower face, the
dial, the walking figures), the stone bridge (deck, piers, statues on plinths, the fallen arch), the castle's terraces
and hour gate, Çark Ustası's hall with its great wheels, the clockmaker's works (wheels, the escapement, the pendulum);
**V** the sea ice (floes, ridges), three ship hulls with decks, castles, masts, yards and a crow's nest, the boathouse
gangway, the lighthouse (its walk, gallery, railing, the keepers' gate piers, the cottage), the hoist, the lens room (the
great lens in its rings, the weight's chain). **Step 3:** I's workbench, lathe, shelves and wall of clocks, the great
movement, the pendulums, the loft's shelves, the clock cases; II's burner, the shaft of warm air, the envelope with its
patches, the winch, the spare baskets, the sewing tables; III's bell pit, the great bronze bell, the bell wheel's frame,
the hanging bells, the ringers' steps. The moving platforms themselves (the figures, wheels, pendulum, swinging bell,
lens, lifts) are drawn by the view; each needs its piece too.

## Edits outside the content files (why)

- `native/demo/chapter_bot.cpp` (the bot is the content's tool): a plate holds bridges too; boarding a moving platform
  (`ride:<id>`); lifts on a line ridden like the turning gears, in every chapter.
- `native/demo/test_chapters.cpp`, `test_play.cpp`: IV and V's tests; the re-pins; II's two columns and the gully's new
  place; the summit gate's height (II's chimney tops at 10 m).
- `native/demo/Makefile`: the digests, `chapter_records_b`, the replays of IV and V in each configuration, the levels step
  checks chapters 4 and 5.
- No edit in Core, Shell, Shell/Demo, `probe_lab.json`, `probe_combat_lab.json`.

## Requests to the integration (stage 2b; stage 2a's still open: the echo-struck gong, help verbs for the slam and the
echo, the view drawing cracked floors and niches)

1. **The slow parry and the platforms.** IV's hour gate is a door that opens for good once she owns Ağır Çekim; the slow
   itself does not touch the clock city's moving parts (it slows foes, projectiles and the keeper only). A gate that
   answers the slow (a wheel it slows enough to pass) would make IV's act 3 its own; it needs the slow to reach platforms.
2. **The view should draw an arc platform's rod** (IV's pendulum, III's swinging bell): the platform is drawn, its rod
   or rope is not.
3. **Teach verbs** for the slow parry and the seal (the teach rows know move, jump, strike, dash, parry, focus, wave,
   lokum, talk, forge).
4. **A hazard near a warm column**: II's burner grate is decoration; once the bot (and the help) handle a hazard under a
   column it could burn.
5. `probe_combat_lab.json` still carries one curly apostrophe (engineer B's file).

## What I could not do, or left open

- All the new shapes are stand-ins until their Tripo pieces exist (the bare tables). Nothing Unreal-side was tested.
- II's record has two deaths in Kızıl Rüzgâr's fight (the bot, not a balance signal; the stage 2a record had one).
- I's street keeps its stage-1 sequence on purpose (the reference the others now differ from); five pairs still share one
  of the six points (the dungeon's house sits before act 3 in every chapter, the end at the street's end).
- The drafts are drafts: flat stand-ins, no cards, no light.

## Files

New: `tools/levels/modules_b.py`, `tools/levels/chapters/4.json`, `5.json`, `tools/levels/tests/test_stage2b.py`,
`native/demo/chapter4_route.txt`, `chapter5_route.txt`, `chapter4_record.txt`, `chapter5_record.txt`, the `ch4_*` and
`ch5_*` drafts and the new `ch1_frame_dungeon_*`, `ch2_frame_*`, `ch3_frame_*` drafts, this report.
Changed: `tools/levels/build.py`, `reach.py`, `draft.py`, `geom.py`, `modules.py`, `chapters/1.json` - `3.json`,
`tests/test_build.py`, `tests/test_stage2a.py`; `Sunturn/Content/Sunturn/Data/probe_feel.json`, `probe_chapter2.json` -
`probe_chapter5.json`; `native/demo/chapter_bot.cpp`, `test_chapters.cpp`, `test_play.cpp`, `Makefile`,
`chapter1_record.txt` - `chapter3_record.txt`, `chapter1_route.txt` - `chapter3_route.txt`, `probe_chapter1_stage1.json`;
`docs/handoff/reports/content__PROGRESS.md`. Removed: `previews/levels/ch1_frame_dungeon_middle.jpg`,
`ch2_frame_dungeon.jpg`, `ch3_frame_dungeon.jpg` (the old dungeons).
