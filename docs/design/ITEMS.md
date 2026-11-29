# Items — the staff grows, her clothes change, the book fills (binding design)

From the creative director, 2026-11-29. Stands on `MECHANIC.md` (every flame keeps the hour it was lit in),
`ACTION.md` (the verbs, the breath), `DIRECTOR_NOTES.md` §60 (the staff with a clock). Turkish summary for the owner:
`docs/design/ESYALAR_TR.md`.

## The owner's order (2026-11-29)
*"Oyunda envanter sistemi oluşsun; asa gelişsin, kıyafet değişsin gibi şeylerle; yanından geçtiğimiz ateşleri
yakma, saat fark etmeksizin yakabilme gibi şeyler. Oyunu sen daha iyi biliyorsun: item sistemi geliştir; bağımlı
edecek kadar ilerlemeli olsun ama karışık olmasın item dizme işleri."* (An inventory: the staff upgrades, clothes
change; things like lighting the flames we pass, lighting whatever the hour. You know the game better: build an
item system with enough progression to hook a player, and no fiddly arranging of items.)

## What it is, in one paragraph
She owns one staff, wears one outfit and carries one or two charms. The staff is never replaced: it **grows**, in
nine steps that can be seen on it. Outfits are few, found or earned, and each changes one thing about how she
moves. Everything she owns is a page of the book she already carries (the Book of Hours); there is no grid, no
weight, no pile of loot. What keeps a player going is that every lamp lit, every long breath and every hidden bell
moves something forward: embers for the next step of the staff, a cog from a place that was hard to reach, a seal
on a street's page.

## Rules of simplicity (binding)
1. **Three slots:** the staff (grows, never swapped), one outfit, one charm (a second charm slot opens once).
2. **No arranging:** no grid, no stacks, no weight, no sorting. Nothing is dropped at random; every item is placed
   in the world or earned once.
3. **One sentence each:** an item is described by its name and one sentence. No numbers on the page, no rarity
   colours, no comparison tables.
4. **It shows on her:** every step of the staff and every outfit changes what the player sees in play.
5. **An item bends a rule, it does not erase one.** The hour of a flame still matters with every item owned.
6. **Two currencies and no more:** embers (**köz**, common) and cogs (**çark**, rare, hand-placed).
7. **One screen:** the book. One hand on W A S D and the mouse reach all of it.

## What she earns
- **Köz (embers).** One for every lamp lit; one for every link of a breath after the fourth; five for a bell rung
  inside a breath; ten when the last lamp of a street burns. Shown as a small count at the staff's foot in the
  book, never as numbers flying over the play.
- **Çark (cogs).** One at every place that takes skill to reach (the lab's high bell is the first), one for each
  street's seal, a few at beats of the story. Three to five a street. A cog is seen in the world before it is
  taken: a small brass glint that turns.

## The staff: nine steps in three parts
Each step costs cogs and embers and is bought on the staff's page while she stands within reach of a lamp that
burns. The steps of a part can be bought in any order; the price rises with how many she already owns in that
part (the first one cog and ten embers, the second two cogs and twenty-five, the third three cogs and fifty), so
the only question the page ever asks is "what grows next".

| part | step | what it does (one sentence) | seen as |
|---|---|---|---|
| **Baş** (the clock and the cage) | **Çift Fitil** / Twin Wick | The cage holds two flames, so she carries two hours and chooses which one burns. | a second, smaller cage under the first |
| | **Kurma Kolu** / Winding Stem | She can wind the clock to move the flame she carries one hour forward or back; three windings, refilled at a lamp she lit. | a crown on the clock's side; three pips on the dial |
| | **Her Saatin Kibriti** / The All-Hours Match | Once, a lamp that turned her flame away takes it after all, whatever its hours; the match returns when a whole street burns. | a white match in a clip on the cage; the clip is empty when it is spent |
| **Gövde** (the shaft) | **Uzun Sap** / Long Shaft | She reaches a little farther. | the shaft a hand longer, a second brass band |
| | **Yay Sap** / Spring Shaft | A vault throws her higher. | a coiled spring under the grip |
| | **Geçerken Yakan** / Passing Flame | At a full run with a lit staff, an unlit lamp she passes within reach lights by itself. | a short side wick on the cage that trails sparks at a run |
| **Uç** (the ferrule) | **Demir Uç** / Iron Ferrule | She can plant the staff on stone edges and sills, not only on iron. | a toothed iron foot |
| | **Çakmak Ucu** / Flint Ferrule | The catch that ends a breath throws a ring of sparks that lights what stands low around her. | a flint set in the foot |
| | **Çan Dili** / Bell Tongue | A bell she strikes holds her breath open twice as long. | a small clapper hung from the cage |

**Guards on the two powers the owner named.** *Passing Flame* never overwrites a lamp that burns and never lights
a lamp that refuses her flame's hour (the lamp says why, as it does to a strike); a lamp lit by passing earns its
one ember and is not a link of the breath, so it neither pays nor holds a breath open: striking by hand stays the
better play. *The All-Hours Match* is one use until a street is complete, can be struck only at a lamp that
refuses her flame, and never moves a lamp that is fixed; *the Winding Stem* moves an hour by one, three times: the
question "which hour does this lamp take, and who holds it" stays a question.

**How the powers are worked (one hand on W A S D):** Q changes which wick burns (an empty wick is an unlit staff,
so it can take a lamp's hour while the other wick keeps its own). The match is a standing act, on purpose: she
stands within reach of a lamp that has turned her flame away and presses E (the key of every standing fire act,
`ACTION.md` §2.2); the lamp's own line names the key while she has a match ("… · E: kibrit"), so the key is
taught at the moment it is needed and a match is never spent by accident. The winding stem is the mouse's wheel,
one notch an hour.

## Outfits: one worn, each changes one thing
Found at beats of the story or earned by a street's seal; changed on the outfit's page at a lamp she has lit.

| outfit | what it does (one sentence) | where it comes from |
|---|---|---|
| **Fenerci Paltosu** / the Lamplighter's Coat (the long teal coat) | Nothing: it is hers. | the start |
| **Kısa Ceket** / the Short Jacket | She turns and steers more in the air. | the first street's seal |
| **Yelek** / the Waistcoat | A strike or a vault costs her no speed. | a beat of the story |
| **Kuşaklı Kaftan** / the Sash Coat | With the hood closed she runs faster and takes a flame without a sound. | a hidden place |
| **Dedenin Paltosu** / Grandfather's Coat | Her breath stays open longer; she runs a little slower. | the story's turn |

The four figures of the heroine's round 3 (`pipeline/_explore/lale_round3/r3_a` to `r3_d`) are the same woman in
four outfits; with `r3_e` they are the wardrobe. Each is a body the stage 1 recipe can put on the motion.

## Charms: small, one sentence, one slot
| charm | what it does |
|---|---|
| **Sabah Camı** / Morning Glass | Every flame in sight shows its hour on a small dial, and every lamp the hours it takes. |
| **Lokum'un Çıngırağı** / Lokum's Bell | Her companion goes and sits under the lamp that holds the hour the nearest refusing lamp wants. |
| **Usta'nın Yüzüğü** / the Master's Ring | The first link of a breath earns double. |
| **Kör Fitil** / Blind Wick | A closed hood keeps its last hour for one more take. |
| **Gece Yağı** / Night Oil | A lamp she lit cannot be overwritten by a passing flame of another hour. |

## The book is the only screen
Opened with **Tab** (and closed with it); the play stands still behind it. Four pages, turned with A / D; W / S move
on a page; a left click takes or wears; a right click closes. The pages: **Asa** (the staff drawn large with its
nine places, the owned ones inked, the next ones in pencil with their cost), **Üstüm** (her figure and the
outfits she owns), **Tılsımlar** (the charms), **Sokaklar** (one line a street: lamps lit, her longest breath,
cogs found, the seal). Her grandfather's hand is on the pages: an item's one sentence is his note.

## What makes a player come back (the loop)
A breath gives embers now; embers and a cog give the staff's next step within the hour; that step opens a place
that was out of reach, where the next cog is; a street's page shows what is still dark; a seal gives an outfit. No
timers, no daily chores, no chance. The pull is that the next thing is always in sight and always hers to reach.

## What the game says without any item (the floor the items stand on)
A lamp that turns a flame away says why at that moment, in one line beside it ("05:00 – 09:00 arası bir ateş
ister"), and when no flame of such an hour burns anywhere it says that at once. A lamp whose hours are limited
wears a small mark in their colour, as the lab already draws. The charms add to this; they are never what makes a
street fair.

## How it meets the rule
- An item's effect is a named modifier the rules read (`reach_bonus_m`, `vault_gain`, `pass_light`, `twin_wick`,
  `wind_charges`, `match_charges`, `bell_window_mul`, `breath_window_mul`, `air_control_mul`, ...). With nothing
  owned every modifier is neutral and every existing record replays to its digest.
- A record names the items it was played with, as it names its tuning; a purchase or a change of outfit made
  while a record runs is an event of the record, as a retune is.
- What she owns and has earned (items, embers, cogs) has a digest of its own; the rules' digest reads an item only
  through what it does. Embers are earned in every old record too, and move no old digest.
- Portable core: `Core/st_items.{h,cpp}`; data: `Content/Sunturn/Data/items.json` (id, slot, names, the one
  sentence in Turkish and English, costs, modifiers, what it shows). The shell only draws and saves.

## Phases
- **I1, in the feel lab, with what we own** (no new generated piece): the model, the data, embers, four cogs
  (the high bell; the round's seal; a place only a vault or a struck bounce reaches; a breath of six links),
  four things that work: **Geçerken Yakan**, **Çift Fitil**, **Her Saatin Kibriti** (staff steps, bought) and
  **Sabah Camı** (a charm, found beside the start: the first thing she picks up); the book as a plain page of
  text on Tab; a record for each effect; the keys: Q changes the wick, E strikes the match at a lamp that
  refused. Brief: `docs/handoff/briefs/items_I1_lab.md`. These are the lab's keys: in the chapters Q, E and Tab
  have older meanings (Lokum's call, the hands, the astrolabe: `ACTION.md` §2.2), re-homed under the left hand
  when the chapters take the one-hand layout.
- **I2, seen on her:** the staff's nine places as parts of the generated staff; the wardrobe from the round 3
  figures; the book as drawn pages.
- **I3, kept:** saving, the streets' pages, the seals.

## For the owner's eye and purse (asked once, when I1 can be played)
The names. Which outfits he wants first. The staff's nine parts and the outfits not yet rigged need a small
number of calls of the generator.
