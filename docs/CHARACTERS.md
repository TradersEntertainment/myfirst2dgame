# GÜNDÖNDÜ · SUNTURN — People and creatures

Rewritten 2026-11-27 from `docs/design/DIRECTION_V2.md` (binding) and `docs/GAME_BIBLE.md`; edited the same
night after three reviews. Supersedes the old puppet sheets entirely. Technical contract: characters are
**skinned meshes posed by the core through joint transforms** (`DIRECTOR_NOTES.md` §3); rigid parts remain
only for mechanisms (Lokum's lantern, a shaduf, a pole). Proportions are naturalistic (about seven and a
half heads for adults); faces are real and small in frame; emotion is in posture and hands. Colours are
the low-chroma world palette; saturation belongs to light and fire. Ages follow the internal calendar of
`GAME_BIBLE.md` §10 (the present is October 2004 – October 2005; never said).

Rules for every person:
- **Clothes are worn by a life.** Every garment has a place where it is worn thin, mended or stained by the
  work the person does, and the chapter's art pass draws it there.
- **Hands are the face.** At game distance the hands are what a player reads; every person's hand
  business is designed.
- **They acknowledge Lale without a word:** each sheet says how.
- **One gesture to remember** per person, designed as a clip of its own.
- **Murmurs** are recorded by native speakers in the person's language, ordinary speech at overheard
  volume, never subtitled.
- **No costume clichés:** no fezzes, belly-dance silks, pharaoh headdresses, kimono-as-costume, horned
  helmets, yellow sou'westers, red-cheeked peasants. People of their own time — the early 2000s — in the
  clothes their region, age and trade actually wore (in villages and among the old, often older clothes).
- **Not everyone is about him.** Several of these people barely remember grandfather, or never met him.

---

## Lale — the player

**Age 31 · 1.66 m · slim, a little stooped at the shoulders from bending over beds.**
- **Face:** Aegean; strong dark brows; tired eyes; no make-up; a small scar through the left brow (a fall
  from the tower stairs at nine — nobody in the game mentions it). Small in frame; read by posture.
- **Hair:** dark brown, long, worn in one low braid at the nape, a few loose strands at the temples that the
  wind takes; on the ward she pins the braid up, and in F, once, she does it with her hands while she climbs
  the tower.
- **Clothes:** a long charcoal-brown wool coat, bought second-hand in Istanbul, good once, the lining torn at
  the left pocket; under it an unbleached linen shirt (the collar and cuffs show) and a grey wool pullover;
  dark wool trousers; flat brown leather ankle boots, re-heeled. In the warm chapter (IV) the coat is in the
  bag and she wears an indigo-dyed linen jacket over the shirt, sleeves pushed up. The **madder-red scarf**
  — wool, narrow, hand-hemmed, the one strong colour she wears — round her neck in P, I, IV and IX; from X,
  wrapped round Lokum's forelegs and the front of his shell in the cold, under his harness; in F hers again,
  wherever the player leaves it.
- **The fob watch:** a nurse's watch on a pin, steel, pinned to the coat's left lapel and hanging upside
  down so she can read it by looking down. She checks it often (idle clip `check_watch`); after XII the clip
  is removed from her idle set; in F she never looks at it.
- **Bag:** a canvas shoulder bag, brown, the strap knotted where it broke. It carries her things, never the
  tortoise.
- **Lokum's basket:** his own wicker basket with the folded blanket, from the doorstep in P, on her forearm
  when he rides (stairs, rides, between places). The lantern stands up out of it.
- **Carries:** his brass astrolabe on a short chain at her right hip; his matchbox in her coat pocket (a
  plain tin box with a strike strip, the paint worn off where his thumb pushed it open); the book inside her
  coat, her return ticket in its back pocket; a mobile phone in the bag, switched off.
- **How she moves:** a city walk — quick, purposeful, heel first; she stops abruptly instead of slowing.
  Kneels like someone used to kneeling by beds: one knee down, back straight, fast. Lifts things correctly,
  from the legs. Carries a taper cupped against draughts without thinking. When she runs ahead she does
  not look back for Lokum; she waits, arms folded, until he catches up — and in F she looks back.
- **What her hands do:** precise, economical, clean. When idle she presses her thumbnail into her
  forefinger, or stands with both hands in her coat pockets. She holds a lit taper the way she holds a
  syringe, upright and away from her body.
- **What she looks at:** the time; then the thing; then the way out.
- **Acknowledging people:** a short nod, eyes down; she is better with strangers than with the people of
  Saatli. With the old and the hurt she is a nurse: in XII, when the young fisherman comes ashore soaked, she
  takes his wrist and counts his pulse against her watch before she knows she is doing it.
- **The gesture to remember:** her palm laid flat on the door of the house she grew up in, and taken away
  without opening it (P, at the start). Its echo: her two hands cupped around his lantern's glass — tried
  once in P and lowered, done in F.

**Clips** (names final in the core's clip contract): idle, idle hands in pockets, `check_watch`, walk,
hurry, stop-short, turn, hop, carry (one hand forward), carry Lokum's basket on the forearm, reach / use,
hold-interact (crank, untie, wind), push, kneel and strike a match for Lokum (free hand; a held item stays
in the other), kneel and kindle through a lens, cup hands and blow out (kneeling and standing —
`blow_lantern` at his lantern's height), **cup hands round his lantern and lower them** (P, the refusal),
pinch a taper, reach up to a lamp with taper or pole, hang a lamp with the pole's hook, slide a lamp
through a low gap, astrolabe raise / hold / turn / lower, palm on a door, unpin cards from a wall into a
pocket, take bread and pocket it, sit and eat (mat, step), sit on a cushion, step back (arms folded), stairs,
ride (standing in a basket or boat, one hand on the rim), sit (bench, step), lift Lokum into his basket
(two hands under the shell, held away from her), count a pulse, write in the book and draw a line through
a word (standing, book on the forearm), try on stiff gloves, wind the tower clock (two hands on the crank,
whole body).
**Removed from the old set:** hum, happy bounce, look up in wonder, wave, paint in a sketchbook,
shiver idle, reach toward the lantern and stop (it belongs to F).

---

## Grandfather — Sabri Efendi (seen only in traces)

He is never shown: no ghost, no flashback, no face. Everything below is for the people who build the
things he touched, so that his hand is in them. Born 1922; apprenticed as a boy to the town's last
muvakkit; the town's watchmaker; died in October 2004 in his chair by the workshop door.

- **His body, by what it left:** a tall man who stooped; long thin hands, steady at eighty; the left
  thumbnail ridged from a hammer blow at thirty. Size 43 shoes, the heels worn on the outside edge.
- **What he wore:** a dark grey waistcoat over a collarless white shirt, a steel watch chain across it; a
  brown wool jacket gone shiny at the elbows; a grey flat cap; **black cotton sleeve-covers** (*kolluk*) for
  the bench, hung on a nail by the workshop door; a leather apron with a burn on the bib; reading glasses
  mended at the hinge with brass wire; a loupe on an elastic band.
- **His chair:** a low wicker-seated chair with a straight back by the workshop door, the rush seat
  dipped and darker where he sat, one leg mended with a tin sleeve. Beside it, the child's stool: low,
  painted green once, the paint worn to wood on the seat and on the front rung where heels kicked it.
- **His tools:** the tower's winding crank on its nail in the clock room, brass, rubbed bright where one
  hand held it and dull everywhere else; an oil can with a long spout; a set of screwdrivers in a canvas
  roll, each handle wrapped in a different-coloured thread so he could find it without looking; a glass
  cutter; the muvakkit's **sine quadrant** (*rubu tahtası*), its pear wood dark with hands; a printed
  prayer-time calendar (*vakit cetveli*) with his pencil corrections in the sunrise column, for the hills
  east of the town; a brass lighting pole with a hooked tip (for the wedding lamps he never hung).
- **His mark:** a small sun over a key, stamped into every iron bracket and brass collar he made: his door
  lantern, the five wedding lamps and the five empty brackets he put up for them round the square, the
  astrolabe's rim, the brass discs he set for Lokum in Saatli, and — the player who looks will see it —
  Signe's window lantern in the north.
- **His hand in writing:** a careful upright hand in pencil, numbers better formed than letters; dates in
  the top right corner; a ruled line under every entry.
- **Photographs:** none of him is hung anywhere. One ship's crew photograph in a drawer, where his face is a
  boy's face among thirty, never singled out.
- **His habits, visible in the town:** the second glass at sundown; the lantern lit at sunset and never put
  out by him (it burned all night and he trimmed it at dawn); Lokum's saucer always on the left of the step;
  the neighbours' clocks with paper tags in his workshop, each tagged with a first name and a date — he
  repaired the town's clocks for nothing and kept the tags. At the tea house he held the *tavla* dice a
  moment too long; everyone knew.

---

## Lokum — the tortoise

A spur-thighed tortoise (*Testudo graeca*, the Anatolian kind), about seventy-two years old, 38 cm long,
9 kg. The ten-year-old Sabri bought him at the bayram fair from another boy for a box of *lokum*; the name
is that boy's joke, and the town's.
- **Shell:** high-domed, the scutes worn smooth and dull, honey and olive with dark seams; growth rings
  nearly gone; the rear marginal scute on the left chipped by a cart wheel long ago, healed rough; moss in
  the seams after the wet chapters.
- **Skin and head:** grey-olive, heavily scaled forelegs with the thick spurred scales of the species;
  slow dark eyes under heavy lids; a horny beak with a little dandelion green at its corner after he eats.
- **The lantern:** a small brass candle lantern on a leather harness round the shell's widest point,
  buckled under the bridge, padded with felt where it rests on the shell; the old wax drips are on the felt
  pads, never on the animal (the pads were changed when they filled). Four posts, a cap with a ring, four
  glass panes whose tint shows the band of his flame's hour (`MECHANIC.md` R7.2), a candle stub. One pane
  is newer than the others (he replaced it on his second-to-last evening; the log says so). The brass is
  dark with handling except the ring, which is bright. A pea-sized brass bell on the strap, which he wore so
  he could be found in long grass.
- **Glass bands (binding, from `MECHANIC.md`):** lavender `#B4A8F0` before dawn, rose `#FFA8B8` dawn,
  white-gold `#FFF2B0` day, honey `#FFB347` sunset, blue `#7EA2FF` blue hour, vermilion `#FF5E3A` evening,
  aurora green `#8AFFC8` night. Dark when out. The flame itself stays candle-warm.
- **Two flames:** walking, a low flame and a small 1.2 m light; settled, the flame stands up and the light
  opens to 3 m. The change must be visible at game distance.
- **How he moves:** a real tortoise's walk — legs lifting the shell clear, the shell rocking side to side,
  head forward and level; stops dead to look at things; turns his whole body to look, not his head. In the
  cold (X, XII) slower; he tries to dig in at the edges of paths; Lale carries him more, in his basket. When
  lifted he rows his legs in the air and then gives up. When startled he pulls in with a short hiss of air.
  In a gap he shoves through, shell scraping, and whatever bar is in the way is knocked up by the shell.
- **What he looks at:** food; warmth; a flame held near him (whenever Lale holds a lit taper within 2 m he
  turns his whole body to it and stretches his neck toward it); whatever has changed; the next thing that
  matters (the hint system: look → crane at 20 s → plod over and back at 45 s, flame dipped to a bead;
  `MECHANIC.md` R11.3).
- **His places:** in Saatli grandfather set brass discs, each engraved with a small tortoise in a ring, where
  Lokum likes to sit: the house step, the workshop step, by the cupboard gap, in the clock room; they are worn
  bright by him and by feet. In P, once he is awake, he plods to the house-step disc and settles on it on his
  own. Abroad his places are things a tortoise goes to: a sun-warmed flat stone, a clump of mallow, a dry
  plank, the lip of a channel, a cushion's edge.
- **Acknowledging Lale:** he doesn't, beyond following. In F, after the lantern is out and the sun is up,
  he walks to the left of the workshop step where his saucer always was and waits there.
- **The gesture to remember:** settling — the slow lowering of the shell onto the ground, legs folding in,
  and the flame standing up a moment later as if it had been waiting for him to sit.

**Clips:** asleep in basket, wake and stretch the neck, climb out of the basket, walk, turn, look-at, crane,
turn to a flame, settle (flame stands up), rise (flame lowers), hint plod (bead flame), eat, pull in (hiss),
shove through a low gap (shell knocks a latch), ride in his basket (legs row, then still), lifted into a
crate (hiss, pull in), try to dig in (cold), bask (neck and back legs stretched flat on warm stone).
**Removed:** peek out, ride in the bag with the head out, head-butt, walk a treadwheel, ride a hoist bucket
in view, happy wiggle, comic hurry, smile line, knitted shell-cosy, a lead.

---

## Saatli (P and F)

### Nebahat Hanım — the neighbour above the workshop
**74 · small, round-shouldered, strong forearms.** Widow of the post office clerk; has lived above the
workshop for forty years; found him in his chair at night with the tea cold.
- **Clothes:** a faded print cotton dress, a long brown hand-knitted cardigan with the cuffs darned in a
  different brown, thick stockings, house slippers; a white cotton headscarf (*yazma*) edged with **needle
  lace (*oya*)** in small yellow flowers, tied loosely at the nape. In the evening hour she has the scarf
  off her shoulders.
- **At 05:17:** asleep behind closed shutters. **In his evening (the lantern's pool) — her routine at that
  hour, every evening:** at her open window with a tea glass on the sill, watering three geraniums in
  olive-oil tins with a tin can.
- **Her hands:** red-knuckled; water the plants with the can tipped sideways so it trickles; hold the tea
  glass by its rim, never by the body.
- **Her oil can:** on her outside sill at all hours, a small square one with a long spout. Since he died she
  has kept his lantern: filled its oil, trimmed the wick, wiped the soot from the glass — for a year. In F,
  after the sunrise, she lifts it and takes it in.
- **Acknowledging Lale:** in F only, in her real morning: she opens her shutters, looks down, and lets her
  look rest on Lale long enough to be a greeting; then the oil can.
- **Gesture to remember:** the oil can, lifted and set inside.
- **Murmurs (Turkish, for the actor):** at her window in his evening, to the geraniums: *"Hadi bakalım…
  susamışsınız."* — under her breath, now and then, toward the empty chair below, as she has said it every
  evening for forty years: *"Sabri Efendi, çayın soğuyor."* (Heard only by a player standing under the
  window or within 2 m of the bench. It is the only time his name is spoken aloud in the game.)

### Rahmi Usta — the baker
**58 · heavy, bald under a white cloth cap, forearms floured to the elbow.** White vest, apron made from a
flour sack with the mill's print still on it, cotton trousers rolled at the ankle, plastic slippers.
Kneads in a wooden trough in his lit window; the oven burns behind an iron door. Talks to the dough.
- **Gesture to remember:** tossing the ginger cat a crust from the side step without looking, as he has
  every evening for years — and at 05:17 he does it anyway, puzzled, when she turns up early.
- **Acknowledging Lale:** at 05:17 he lifts a floured hand from the trough and holds it still a moment
  (he knows who she is; he was at the funeral). In F, if the lantern stays lit a long time, he steps out of
  the bakery door with floured hands, looks at the lantern for a long moment, then at her, and goes back in.
- **Murmurs:** to the dough: *"Dur bakalım, acele yok."* To the cat: *"Geldin mi sen? Bu saatte?"*

### The ginger cat
A real street cat: lean, one torn ear, white chin. Sleeps on the large pot by the workshop door. Goes to the
bakery side step at sundown for her supper (sunset band). Flattens her ears and growls softly when anyone
touches the pot she sleeps on.

### The town
Townsfolk share one rig with outfits of the time, older clothes on older people: men in flat caps,
waistcoats, collarless shirts, worry beads; women in headscarves with *oya*, cardigans, aprons; a **gevrekçi**
(the İzmir name for the simit seller) in a white jacket with his glass-cased cart; children in hand-me-down
jumpers and plastic sandals (F only, at their corners); the old couple who walk to the fountain garden at
blue hour (he in a pressed suit too big for him now, she with a handbag). A black cat that paces the lane
wall. Pigeons in the tower. In F, a hedgehog in the dry plane leaves by the gate road.
The **tea house** men play backgammon (*tavla*) and drink tea from tulip-shaped glasses; the slap of the
pieces is the tea house's sound. Their murmurs are the talk of men who have known each other sixty years;
in F one says, to nobody: *"Rahmetli zarı avucunda tutardı. Hepimiz bilirdik."* (The late one used to hold
the dice in his palm. We all knew.)

---

## Kapadokya (I)

### Cemal — the pilot
**48 · lean, weather-dark, grey stubble, deep lines at the eyes from squinting at sunrise.** Hıdır's son.
Flies tourists' balloons for the companies in the season, and his own old balloon from his father's field
at the mouth of the side valley when he likes.
- **Clothes:** a grey wool flat cap he pulls down over his eyes to sleep; an old olive army-surplus parka,
  the left cuff scorched brown by the burner; a hand-knitted maroon pullover under it; his own leather
  gloves in the parka pocket; canvas trousers; laced work boots with the toes scuffed white by basket
  wicker.
- **How he moves:** economical, unhurried, a man who has done the same thing every dawn of the season for
  ten years; sleeps instantly, sitting, cap over eyes; wakes all at once.
- **His hands:** tests wind with a licked forefinger held up; checks every rope by pulling it once, hard.
- **At dark (before 05:45, where he sits):** dozes on his bench, cap over eyes; if the field is dark he
  lifts the cap, looks at the sky, makes a small flat gesture of the hand at it — *nothing to see* — and
  pulls the cap back down. **In daylight:** stands, looks at the windsock; if it is stiff he shakes his
  head once and holds the wet finger up.
- **On his burner frame:** a pair of old leather gloves, never worn, stiff, tied to the frame by their cuffs,
  the clear glass in the palm of one. His father made them in 1946 for the man in the book.
- **Acknowledging Lale:** when he first sees the astrolabe at her hip he stops, looks at it, then at her
  face, for a long beat; then he goes on with his work.
- **Gesture to remember:** the thumbs-up, given late and short, looking at the sock and not at her; at the
  top of the climb, the gloves held out without looking at her.
- **Murmurs (Turkish):** to the rooster, waking: *"Tamam, tamam, duyduk."* To the burner: *"Hadi oğlum."*

### Hıdır (dead two winters)
Seen only in his work: the patched fire balloon (nineteen patches of sheet cotton, sewn in 1946, kept folded
under a tarpaulin in the pottery yard), and the gloves.

### Village
A potter at a kick wheel (Avanos clay, red), the rooster (a big red Anatolian rooster, a working bird), a
tethered horse, a tabby on a kilim. Women of the village in *şalvar* and printed headscarves, cardigans over
everything at dawn. Far off on the plateau, the companies' balloons, tourists' heads along the basket rims.

---

## Nil (IV)

### Mansur — the farmer
**65 · tall and dry, long-armed, a little lame in the left hip.** He carried grandfather's water at ten,
the June his mother nursed a foreigner with the fever; he remembers the forty days well, the foreigner's
shaking hands, his mother's anger at the cost of the quinine.
- **Clothes:** a faded grey-blue cotton *galabiya*, sweat-darkened at the back and hitched into his belt for
  work; a white cotton cloth wound loosely round his head over a knitted skullcap; rubber sandals cut from
  a tyre; a staff of palm wood worn pale at the grip.
- **Round his neck on a cord:** a steel pocket watch, its lid engraved with the clock tower of Saatli, and
  the clear glass threaded beside it. The watch runs: he winds it every morning and it loses a few minutes
  a day; at noon he checks it against the sun.
- **At noon:** lunches on a reed mat in the palm shade with his grandson — flat bread, onions, white
  cheese, a porous clay water jug sweating on its stand, a twist of paper with candle ends for the lamp at
  home; now and then lifts the watch, looks at it, then at the sun, and lets it drop. **At dawn (his
  hour):** at the shaduf, working the pole with long even pulls, his hands over the boy's.
- **Acknowledging Lale:** he breaks bread and holds half out to her before he has looked at her properly;
  when he does look and sees the astrolabe, he holds the look and nods once, slowly.
- **Gesture to remember:** sliding the glass off the cord into her palm and closing her fingers over it
  with his; keeping the watch — turning the lid to show her the tower, then tucking it back into his
  *galabiya*.
- **Murmurs (Egyptian Arabic, native actor):** to the boy, ordinary instructions; at the shaduf, a working
  chant of one repeated line, newly written for us (not a recorded folk song).

### Sayyid — the grandson
**10 · barefoot, in a galabiya too long for him, the hem held up in one fist when he runs.** Eats fast,
watches Lale's tortoise more than Lale. At the shaduf he is the age Mansur was.

### The ferryman (IV1)
Middle-aged. At noon he is at his meal in his house by the landing, his boat tied up; a man's voice answers
the jetty bell from inside and nobody comes. In the mid-morning he is on his felucca mending a net.

### Animals
Cattle egrets by the field and on the buffalo's back; a donkey in the only shade; a temple cat on a statue's
paw; pigeons at the pigeon tower.

---

## Prag (IX)

All four are in their late seventies. One townsperson rig, four outfits, each with three states: **at the
window / away / asleep** (shutters closed). What parted them is their own: a denunciation in the spring of
1948 (`GAME_BIBLE.md` §5 IX). None of it is said.

### Jiří — the baker (house at x 70; dawn)
Big, slow, white-haired, flour in his eyebrows. Bakers' whites with a grey wool cardigan over them; felt
slippers. Kneads rye dough at his window at dawn. He does not remember the lodger. **Gesture:** slaps the
dough, then wipes his hands on his apron and puts one on the basket as it passes.

### Věra — the seamstress (x 76; day)
Thin, upright, grey hair in a bun with a pencil through it, reading glasses on a chain, a pincushion
strapped to her left wrist, a patterned house apron (*zástěra*) over a blouse. Sews at an old treadle
machine at her open window by daylight. **Gesture:** bites off a thread; when the basket stops between her
window and Ladislav's, she reaches out and puts her hand on it after his, and leaves it there.

### Ladislav — the clockmaker (x 82; late evening)
Small, neat, bald, a jeweller's loupe pushed up on his forehead even at bedtime; a knitted waistcoat over
pyjamas; tea in a plain glass mug. Maintains the astronomical clock by day, as his father did; it was his
father's attic the lodger lived in. **Gesture:** at the window he raises his mug very slightly toward the
house next door — to Věra — and then drinks; at the basket, his hand first.

### Marta — the restorer of the clock's figures (x 88; the real evening)
Stout, quick, short grey hair, a man's corduroy jacket with sawdust in the pockets, half-glasses. She
carves and mends the wooden figures of the astronomical clock; her workshop window holds the dismantled
apostles under repair, numbered, a hand here, a head there. She has mended the golden rooster. She kept
the glass on a shelf with the bills for fifty-six years. **Acknowledging Lale:** she looks at the astrolabe,
laughs once through her nose, shakes her head, and taps the basket line. **Gesture:** tapping the line,
then pointing along it at the closed windows; at the end, dropping the glass into the basket without
looking and shutting her window before it reaches the bottom.

### Bohumil — the lamplighter (IX1)
About 70, in a grey work coat and cap, a bad right knee; sits on a bench on the castle hill with the long
brass pole across his lap. He lit the gas lamps by hand until the last of Prague's were converted, and since
the city brought gas back to one street there he has the key to their clock valves again. He did not know
grandfather. **Gesture:** handing over the pole with both hands, like a rifle on parade, and then rubbing
the knee.

---

## Japonya (X)

### Shōkei — the nun
**76 · small, quick for her age, shaved head under a knitted grey wool cap.**
- **Clothes:** dark indigo *samue* work clothes for chores, padded, patched at the knees; a wool scarf;
  **black rubber boots** in the snow (not wooden clogs); for the evening service a black robe and a small
  brown *rakusu* over it; prayer beads round her left wrist.
- **How she moves:** short steps, never hurried; sweeps snow from the veranda with a bamboo broom in long
  strokes; slides the hall doors shut at 21:00 with both hands, one panel then the other, and bows once to
  the empty hall.
- **Her hands:** chapped red, steady; lays incense in the tray's groove with a small brass spatula, pressing
  the pattern with a seal, without looking; keeps her own stick of incense burning in a holder on the bottom
  step.
- **Acknowledging Lale:** she sets out a second cushion on the veranda beside her own when Lale arrives, and
  goes on sweeping.
- **After a wrong bell:** she does not hurry; she points with her chin at the round window, then lays fresh
  incense.
- **Gesture to remember:** at the bell's first stroke with the moon in the window, she slides one door open
  and steps out onto the veranda in her boots; the laugh — once, short, surprised; then she takes the glass
  out of the window paper and gives it. Later, laying tomorrow's incense, a square of new paper where the
  glass was.
- **Murmurs (Japanese, native actor):** the evening sutra under her breath while she sweeps; to the snow
  cat, ordinary scolding.

### Animals
A grey snow cat that sleeps on the warm rock by the fourth lantern. The monkeys are not seen: at this hour
they are in the forest; their tracks in the snow round the persimmon tree, a bitten fruit.

---

## Kuzey (XII)

### Signe — the keeper
**80 · tall, big-boned, slow on her knees, a long face with pale eyes.** Once the keeper's wife, then the
keeper herself; she lit the great lamp for fifty years until her knees stopped taking her up the tower.
- **Clothes:** Halvor's old fisherman's sweater, undyed grey wool, far too big for her, the elbows darned
  twice in two different hands (hers, and his mother's long ago); a dark wool skirt over wool trousers;
  rubber boots; a headscarf in the wind; on the pier, an old dark-green oilskin coat.
- **Her lantern:** a window lantern on an iron bracket stamped with a sun over a key. She lights it every
  evening at eight (fixed flame 20:00, blue glass). On the sill beside it, a bundle of tapers wrapped in
  oilcloth. Her table inside is set for two.
- **How she moves:** a hand on something always — the rail, the door frame, the table; rings the fog bell on
  the pier with long pulls and then stands still to listen.
- **Acknowledging Lale:** sees the astrolabe; looks at Lale's face for a long time (she is looking for his);
  goes in; comes back with the lighthouse key and the clear glass together in one hand.
- **Gesture to remember:** making the young fisherman's rope fast on the pier cleat, and then pulling out
  the second chair for him.
- **Murmurs (Norwegian, native actor):** almost none; to the young man, ordinary scolding and soup.

### Eirik — the young fisherman
**24 · in dark-orange worn PVC oilskins and a wool cap, soaked, shaking.** Rows home down the lane in the sea
smoke by the electric light at his bow; sits at Halvor's place with the soup and does not know what the
chair is. Lale takes his pulse.

### Halvor (dead fifty-three years)
One photograph on Signe's wall: a big young man on a boat's gunwale. Never looked at closely by the camera.

### Animals
A cat in a cabin window. Nothing else.

---

## Design rules for all figures
- Read the silhouette first: posture and hands, then clothes in two or three big value shapes.
- Wear and repair are drawn where the work happens (knees, cuffs, elbows, hems).
- Eyes have life (a blink, a look-at) but are never large; no dot eyes, no blush.
- Every person passes the side-view silhouette test in each key pose.
- Nobody performs for the camera. People do their work; Lale passes through it. Animals are animals.
