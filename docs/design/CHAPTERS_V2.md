# Chapters v2 — the v1 chapters on Işığın Saati

Status: **final, binding** (2026-11-27, after the stress tests). Rules are cited from
`MECHANIC.md` (`R…`), data shapes from `CORE_DELTA.md`. Places, chapter hours, arcs, characters
and tone are those of `GAME_BIBLE.md` and `docs/chapters/*.md`; what changes is listed per
chapter. Positions are scene space (x right, y up, z into the screen), metres. P and I are at
build detail; IV–F are briefs. The chapter documents in `docs/chapters/` are rewritten from this
file.

Authoring rules for every chapter:
- Every hour window on the progress path follows band edges within the hours the player can make
  there (V15). Every visible open flame is a flame prop (V16).
- Pools that matter hold two familiar changes, with the same kit visible outside the pool
  (MECHANIC §4); by day two of them are silhouettes.
- Each "second right answer" ships as `solutions/<id>_alt.sol` or is cut.
- Lokum's candle at chapter start: **P out (asleep), I out, IV out, IX out, X lit at 20:10, XII
  lit at 22:40, F out.**

---

## P — Saatli, "Duran Saat" (The Stopped Clock) · 05:17 fixed · no astrolabe, no lens

**New idea:** *a flame carries the hour of its fire and passes it on; its light makes things
live by that hour.* Taught in minutes 3–6, without a word and without turning the sky.

**The town breathes.** Asleep before dawn, not frozen: cats turn their heads and pace walls,
laundry stirs, one window snores, a moth circles an **electric** street lamp, the baker kneads
in his bright window (his oven burns behind its iron door), the fountain trickles. Only the
clocks are still. Grandpa's lantern is the only other open flame in town, and the only honey
glass.

### Layout changes (everything else as `docs/chapters/P_saatli.md`)
- **Z0 doorstep (x 0–14):** Lokum asleep in his wicker basket on the step (x 4.0, z 0.9),
  lantern cold. The **matchbox** on the bay-window sill (x 5.2, y 1.1).
- **Z2 fountain:** the fish and the bribe are removed.
- **Z3 square / bakery side step** (x 99.5, z 2.0): where the cat is fed in the evening.
- **Z4 workshop door (x 100–112), door at x 106.0:**
  - **Grandpa's lantern** (`Dedemin feneri`) on an iron bracket left of the door, flame point
    (104.6, 1.7, 0.9), fixed flame 18:47, reach 1.5 m, honey glass. He lit it at sunset on his
    last evening; nobody has had the heart to put it out.
  - A **tin of tapers** under it (x 104.2, y 1.0).
  - The SAATÇİ sign becomes a **shop clock** with brass hands and a **sun/moon aperture**
    (centre 105.2, 2.5, 1.0; anchor within the pool).
  - **Small pot** of akşam sefası within 1.0 m of the flame point (x 104.0).
  - **The neighbour's window** above the door (anchor 104.8, 2.9, 1.2, inside the pool): at
    05:17 shuttered; at 18:47 she sits at the open window with a tea glass, watering her
    geraniums.
  - **Large pot** at x 108.4 with the ginger cat asleep on it (anchor 108.4, 0.75, 0.6), the key
    under it; medium pot with the snail at x 107.3.
  - A brass **paw mark** on the step at x 110.2 (settled pool reaches the cat, not the lantern's
    objects).
- **Z5 workshop interior (a room):** Lokum's old basket by the stove; Grandpa's **hanging oil
  lamp** (cold flame prop, optional); his wall clock with an aperture.
- **Z7 clock room (a room):** the small **setting dial** with an aperture beside the pedestal;
  a paw mark 1.0 m from it.

### Puzzles
**P1 · Lokum'u Uyandır / Wake Lokum** (minute 0–1.5) — interact, Lokum.
Pick up the matchbox: Lale pockets it. E at Lokum: she kneels and
strikes a match → a plain 05:17 flame (lavender glass). He wakes, stretches, the bell tinkles
(`lokum_awake`) and he follows. **Nothing else changes:** his pool is quiet.

**P2 · Kedinin Akşam Yemeği / The Cat's Supper** (minute 3–6) — ★ the rule.
- *On arrival:* the tower reads 5:17. Under Grandpa's lantern, in a small honey pool with
  drifting motes, the shop clock reads 6:47 and its aperture shows **the sun sinking into the
  sea**; the akşam sefası are open; the neighbour above sits at her window with tea, watering
  geraniums; the pool plays swallows and far gulls in the pre-dawn hush.
- Door: locked; Lale glances at the pots. Large pot: the cat flattens her ears and stays put.
- *Try plain Lokum:* send him to the paw mark → he settles, the flame stands up, the 3 m pool is
  quiet. Nothing happens.
- *Try the taper:* take a taper, E at Grandpa's lantern → it catches 18:47 (honey collar). Held by
  the cat, she wakes, stretches and trots to the bakery side step, where the baker (05:17,
  kneading) tosses her a crust: two hours meet kindly. Lale tries to lift the pot: hands full.
  She puts the taper back → it goes out → after a beat the cat strolls back to her pot.
- *Solution:* taper lit at the lantern, E at Lokum → the younger flame gives: Lokum takes 18:47,
  his glass turns honey. Send him to the paw mark: the evening pool opens over the step, the cat
  goes to supper, Lale lifts the pot → **key** (`has_key`). Key on the door → `door_open`.
- *Second answer:* Lokum following with 18:47, standing within 1.2 m of the cat's anchor.
- *Hint:* Lokum cranes at Grandpa's lantern; the notebook: the lantern and a cat at
  a bowl, painted honey.

**P3 · Merdiven Altı / Under the Stairs** (minute 6–7.5) — sending.
Stair gate latched; send Lokum through the 30 cm cupboard gap; he head-butts the latch
(`gate_open`). *Optional:* light Grandpa's hanging lamp with a taper from an evening Lokum → his
corner lives at 18:47: the wall clock's aperture shows sunset, the stove ticks warm, the kettle
hums and two tea glasses stand ready on the tray, and nobody sits down (`DIRECTION_V2.md` §1: the
hour comes back, not the person). It stays lit when they leave.

**P4 · Saat Odası / The Clock Room** (minute 7.5–8.5) — reward.
The astrolabe cutscene (unchanged). Inside it, **only if Lokum's flame is in the sunset band**:
he is set on the paw mark and the setting dial in his pool swings to 6:47, its aperture to sunset,
while the great face stays at 5:17, out of his light (foreshadows F). Otherwise the beat is
skipped; no kindle is ever scripted. Fade to the gate road: the town's own 05:17 life sees them
off (the black cat pacing, the baker waving). Chapter complete.

### Hour table (P)
| Object (`of_place`) | Anchor | 05:17 (sky) | 18:47 (Grandpa's) |
|---|---|---|---|
| shop clock, wall clock, setting dial (hands step, aperture) | dial centre | 5:17, moon | 6:47, sun sinking |
| akşam sefası (small pot, large pot) | flower heads | shut | open |
| neighbour at the window | window, chest height | shuttered | at the window: tea, watering can (sunset band 15:30–19:30) |
| ginger cat | large pot, 0.75 m | asleep | supper at the bakery step (sunset band) |
| Grandpa's stove (optional) | stove | cold | ticking warm, kettle hums |

**Rooms:** workshop interior, stair shaft, clock room. **Latches:** `lokum_awake`, `has_key`,
`door_open`, `gate_open`, `astrolabe_set`.
**Assets (≈ 1.5 days):** `sat_door_lantern`, `sat_shop_clock` with hands and aperture disc,
`cmn_taper`, `sat_taper_tin`, akşam sefası in two states, the neighbour (townsperson rig + outfit:
window idle, watering), shutter states, setting dial with aperture. Removed: `fish`.

---

## I — Kapadokya, "Balonların Vadisi" · arc 04:45–07:15 · start 05:10 · hour 06:05

**New idea:** *kindle under the sky you want; the flame keeps that hour when the sky moves on.*
(The astrolabe is also learned here.) Lokum's candle is out on arrival, so the rooster stays a pure
sky lesson.

### Layout changes (everything else as `docs/chapters/I_kapadokya.md`)
- **Wind (sky, global):** still before sunrise (< 05:45), a steady dawn breeze from 05:45.
  **First light is 05:45** for every sky condition in the chapter (the rooster included).
- **The field, one frame** (the field camera zone pulls back to 20 m): the pilot's **bench** at
  x 161, the **basket and burner** at x 165, the **windsock pole** at x 173.
- The **pilot**, once woken, waits on his bench (anchor 161.0, 1.0, 0.6: his chest). He is ready
  only **while it is daylight where he sits** (local ≥ 05:45); otherwise he dozes, cap over eyes.
- The **windsock** with a pennant and a tea glass on a stool (three calm tells), anchor at the
  pole foot (173.0, 0.6, 0.6): limp while it is **before dawn** there (local < 05:45), stiff in
  the breeze otherwise. All other cloth, grass and smoke follow the sky.
- Paw marks: `paw_bench` at x 161.6, `paw_sock` at x 172.4 (pools 6 m apart never touch); the
  tunnel paw mark stays.

### Puzzles
**I1 · Horoz / The Rooster** — unchanged: corn to the perch; turn to first light (≥ 05:45); he
crows; the pilot wakes (`pilot_awake`) and walks to his bench.

**I2 · Ateşleyici / The Burner** — teaches kindling.
Gate: send Lokum through the tunnel (`gate_open`). The pilot points at the burner. A taper at
Lokum does nothing (both cold; Lale pats her pocket for the matchbox). The prompt over Lokum shows E + a match: Lale
kneels and strikes a fresh flame at the sky's hour; the rim shows his flame glyph. Taper from
Lokum → burner (reach 0) → it roars, the envelope fills in three stages. When she next turns the
sky, his glyph stays put and a small cloud of motes appears around him: the first kept hour.

**I3 · Durgun Hava / The Calm** — ★ the rule.
- Ropes: rope A unties; rope B is under the pottery cart → push it (unchanged).
- In daylight the pilot stands, looks at the stiff sock, shakes his head and holds a wet finger to the wind. Turned
  back before dawn, the sock hangs limp, but the field is dark and he dozes, waving at the dark sky. **The
  sky can give calm or light, never both.**
- **Answer B (the hinted one): calm at the sock.** Turn the sky before 05:45, kindle Lokum there
  (lavender), send him to `paw_sock`, turn to daylight: the pilot is up in the gold valley and
  8 m away the sock hangs limp in a small lavender island, pennant still, tea steam straight.
  He looks, gives a **thumbs-up** (`pilot_go`).
- **Answer A: light at the bench.** A daylight-kindled Lokum (the I2 flame does) settled on
  `paw_bench`; turn the sky back before dawn: the valley sinks into lavender stillness, except the
  bench, where the pilot stands up in rose light, looks at the limp sock, thumbs-up.
- **Answer C: a taper** with the right hour held at either anchor while the sky gives the other.
- *Wrong tries:* a lavender Lokum at the bench under a dark sky: a lavender pool and a dozing
  pilot (which also refutes "he just needs a lamp"). A rose Lokum at the sock under a still sky:
  the sock flaps stiff in a small rose pool of breeze while every other cloth hangs still.
- Board when `rope_a && rope_b && burner_lit && stage >= 3 && pilot_go`.

**I4 · İlk Işın / The First Ray** — unchanged; the catch reads the sky only. A settled Lokum's pool
rides up with the basket (allowed in play, never in marketing; nothing of the place rides in it).

**Expressions:** `light_at_pilot = hour_at(pilot, 5.75, 23.0)`, `calm_at_sock = hour_at(windsock,
23.0, 5.75)`; trigger `pilot_go` when `pilot_awake && light_at_pilot && calm_at_sock` (latched).
**Latches:** `rooster_home`, `crowed`, `pilot_awake`, `gate_open`, `burner_lit`, `stage`, `rope_a`,
`rope_b`, `cart_moved`, `pilot_go`, `aboard`, `lens`.
**Assets (≈ 0.5 day):** pilot bench, `doze` and `stand_ready` clips; pennant and stool tea glass
(two states); two paw marks; Lale `kneel_kindle` (shared).

---

## IV — Nil, "Öğle Güneşi Tapınağı" · arc 10:00–14:00 · start 11:40 · hour 12:00

**New idea:** *a lens kindles an hour the sky here cannot reach.* Candle out at the start.

**IV1 · Kayıkçı / The Ferry** — unchanged (sky).

**IV2 · Şafak Şadufu / The Dawn Shaduf** — ★.
- The water vessel that counterweights the temple door needs the channel filled. Lale hangs from
  the forecourt shaduf's pole: the stone counterweight is too heavy for her; no pour.
- The **farmer** (new) and his **grandson** lunch in the palm shade at x 152 (anchor 152.0, 1.0,
  0.4). He waters his own field with the shaduf at x 156.5 only at dawn (dawn band); the channel
  fills as a side effect. Asked, he points east, at where the sun rises, and gives Lale bread.
- The channel leaks at x 154.5; paw mark on the hole.
- The rim now shows one lit socket (Dawn) and the ↑/↓ glyph. Dawn → Lokum (rose bloom) → send him
  to the hole: his weight plugs the leak and his 3 m pool covers the farmer (2.5 m) and the shaduf
  (2.0 m). In the white noon he gets up in a rose pool of cool morning, waves his grandson along
  and works the shaduf: three pours, the vessel sinks, the slab grinds up (`door_open`).
- *Wrong tries:* unlit or sky-kindled Lokum on the hole: leak plugged, lunch goes on. Dawn Lokum
  walking past: the farmer half-rises, then sits back down.
- *Second answer:* a Dawn taper held at the farmer while Lokum (any flame) sits on the hole.
- Data: `channel` rate = `if(state(farmer, work), 0.12, 0) - if(lokum_on_hole, 0, 0.08)`; no clip
  events.

**IV3 · Işık Aktarması / The Light Relay** — unchanged (sky).

**Assets (≈ 1.5 days):** farmer and grandson (townsperson rig, two outfits): lunch, rise, shaduf
work; reed mat; the dynamic shaduf.

---

## IX — Prag, "Orloj" · arc 18:30–21:30 · start 18:40 · hour 20:00

**New idea:** *flames left behind keep their hours; many hours live side by side.* Candle out at
the start.

**IX1 · Fenerci / The Lamplighter** (bridge).
The lamplighter lends his **pole** (carries a flame under a hood; no pool while carried). The five
bridge gas lamps have a **clock valve** (`catch_if: between(kindle_hour, 19.5, 4.0)`). A pole lit
from an 18:40 flame is refused even after the sky is turned to 20:00: the flame remembers (honey
hood, the valve's tiny dial shows the moon). Fix: kindle Lokum after 19:30 and touch him with the
old pole: the younger flame gives. Lit lamps keep their blue hour when the sky is turned back and
light their carved house signs (the door code, unchanged).

**IX2 · Dört Saatli Sokak / The Street of Four Hours** (x 70–88) — ★ the centrepiece.
- **Four identical narrow houses** at x 70, 76, 82, 88, each with the **same kit**: a laundry line,
  a window box with sabah sefası and akşam sefası, a cat on the sill, and a sun/moon house sign
  above the door. Each of the first three has an oil lamp on a bracket at 2.2 m in front of its
  window (reach 2.5 m; any flame lights it).
- Residents, the latch (anchor at the window, chest height): **x 70 the baker** kneads in the dawn
  band; **x 76 the seamstress** sews at her open window in the day band; **x 82 the clockmaker**
  (Grandpa's old friend) takes his bedtime tea in the evening band (21:00–23:00). **x 88 the
  puppeteer** keeps the sky's hour: her shop is open 18:30–20:30.
- The puppeteer sends the golden rooster down the street's pulley basket only when every window
  on the line is open.
- *Solution (any order):* Dawn → Lokum → pole → lamp 70; Noon → Lokum → pole → lamp 76; sky to
  21:00–21:30, Gök → Lokum → pole → lamp 82; sky back before 20:30. Four hours in one street: at
  70 frost, smoke, morning glories and the baker; at 76 sheets out, the cat belly-up, the
  seamstress; at 82 akşam sefası, a curled cat, the clockmaker's tea; at 88 the real blue evening.
  `street_ready` (all four at their windows) latches; the basket passes 88 → 82 → 76 → 70 with a
  gesture at each window, then down to Lale: the **rooster figure**.
- *Wrong tries:* each lamp shows its house at the hour it was given (the baker in his nightcap at
  noon, the seamstress's shutters shut at night); each house's sun/moon sign shows the hour its resident keeps.
- *Second answer:* the clockmaker accepts any evening-band flame.
- *Pitch clip (storyboard):* one pole lighting the identical houses' lamps one after another,
  each house changing hour, then the wide shot.

**IX3 · Dişli Takımı / The Gear Train** — unchanged.

**Assets (≈ 2.5 days):** one narrow-house kit reused four times; one resident rig with three
outfits (at window / away / asleep); laundry, window box, cat-on-sill and sign in their states;
pulley basket; `cmn_bracket_lamp`; valve dial.

---

## X — Japonya, "Kar Tapınağı" · arc 20:00–23:30 · start 20:10 · hour 22:00

**New idea:** *in a kept light, things that count time stand still.* Candle lit at 20:10.

**X1 · Maymunların Takası / The Monkeys' Trade** — unchanged (sky).

**X2 · Taş Fenerler / The Stone Lanterns** — ★ (needs Noon).
Five stone lanterns (x 152–184, reach 1.5 m), a drift at each foot hiding a carved mark (three
seal signs, two waves). Lit with an evening flame: the lantern glows, the drift stays. With a
**Noon** flame (Noon → Lokum → taper → lantern) the drift slumps and drips (`scale_y` by `here`:
day band slumped) and the mark shows while the lantern burns. *Second answer:* a Noon taper held at
a drift (anchor on the drift's top), if V7 finds the delivery; otherwise cut.
*Shade toy (optional):* a snow cat asleep on the warm rock by lantern 4 (`lale_shade`): Noon wakes
her to sunbathe; Lale standing between keeps her asleep.

**X3 · Tütsü ve Çan / Incense and Bell** — ★.
- The hall is a room. The monk slides its doors shut at 21:00 (doors' anchor on the veranda, 2.0 m
  from the threshold paw mark; open in local 05:00–21:00). Following Lokum stops at the foot of
  the veranda steps (segment `follow: false`, ≥ 2.5 m from the doors' anchor); sent to the
  cushion paw mark he always enters through the cat-gap.
- Lay the seals; light the incense with a taper (`if: hour_at(hall_doors, 5.0, 21.0)`: the monk
  is there to allow it; the taper is spent and returns to its bundle). The ember counts **one
  hour of forward sky** (`per: sky_forward`, `while: in_sky(tray)`) and drops a chime-weight each
  quarter; the last weight pulls the striker: **the bell sounds by itself** when the ember ends.
  It must sound while the moon sits in the round window (22:05–22:20). Lit by 21:00, the ember is
  done by 22:00: **the sky alone cannot do it.**
- **Answer A (hold the ember):** light it before 21:00, turn on, send Lokum to the cushion by the
  tray: the ember holds still, smoke straight. Turn on by what is missing, call him away; it ends
  as the moon arrives.
- **Answer B (hold the doors):** a blue-band Lokum (e.g. kindled from the sky at 20:30) settled on
  the threshold paw mark keeps the doors open and the monk sweeping; turn to ~21:10, go in, light
  the incense; the tray is in another room, so the ember counts with the sky to ~22:10.
- *Wrong tries:* the bell under cloud rings beautifully; the monk points at the window and lays
  fresh incense (`reset ember 0`; never a latch).

**Assets (≈ 1 day):** five drifts in two poses, sliding doors with the monk's slide clip, cushion
paw mark, snow cat on the rock (existing cat set).

---

## XII — Kuzey, "Kuzey Feneri" · arc 22:30–01:30 · start 22:40 · hour 00:00

**New idea:** *a beam throws its flame's hour far away; a flame lit for someone carries their
hour.* Candle lit at 22:40. The sea never parts: the tide is the sky's.

**XII1 · Gelgit / The Tide** — unchanged (sky; tested on entry).

**XII2 · Fener / The Lamp** — hoist Lokum, wipe the lens, set long–short–short (unchanged), and
**Lokum lights the great lamp** (companion interactable, not a one-shot: it repeats whenever he is
at the wick with a different hour). A taper bundle in the lantern room; the lamp also takes a
taper (Lale climbs the ladder there anyway). `lamp_lit` latches the first time.

**XII3 · Kayıp Tekne / The Lost Boat** — ★.
- On the pier the **keeper** lights her window lantern every evening at 20:00, as she has since
  a boat did not come back long ago; her table is set for two (fixed flame 20:00, blue glass).
  Tonight a young fisherman's boat is lost in the fog.
- The beam (plane x/z, 8 wheel steps, one of them exactly on the boat) carries the lamp's hour.
  The **fog banks** (opaque stylised meshes, `scale_y` and visibility by `here`): fog in night and
  evening bands, thick pink sea-smoke in the dawn band, clear in day, sunset and blue. The **boat**:
  heads home in the blue band (supper), otherwise drifts.
- *Deducible answer:* taper from the keeper's lantern → Lokum (the younger gives) → he lights the
  lamp at 20:00. The beam clears a blue lane and the boat turns for home; with the rhythm set,
  `boat_home` latches and it rows home down the lane. The keeper watches it come in: a boat comes
  home, not the one she waits for.
- *Second answer:* the Blue Hour lens.
- *Wrong lights:* the 22:40 start flame: fog stays, the boat drifts. **Dawn:** the fog thickens
  pink along the beam and the boat's horn sounds, lost in it. **Noon:** a clean lane, the boat drifts,
  the skipper eats lunch on deck and waves. Evening and Midnight: fog stays.
- `boat_home := sweep.boat && hour_at(boat, 19.5, 21.0) && rhythm.done`.
- Then midnight: the aurora's curtain sinks through the beam → lens **Midnight**.

**Assets (≈ 1.5 days):** seven fog-bank meshes (two states), the keeper's window lantern and table,
boat paths (home, drift) and horn; beam tint by band.

---

## F — Saatli, "Gündöndü" (finale) · 05:17 fixed until the lantern is put out, then the full day

**New idea:** *a kept hour ends when you put out its flame and let the sky come.* Candle out at
the start; Grandpa's lantern still burns 18:47. Until it is put out the astrolabe kindles but
does not turn Saatli's sky. Story and tone: `DIRECTION_V2.md` §3.

**F1 · Beş Fener / The Five Lamps** — ★.
Grandpa made five lamps for the town's festival and never hung them (clear glass, reach 4 m).
Lale hangs and lights them. Each corner shows what it waits for, and each lamp asks a different
tool:

| Corner | Waits for (each corner latches) | Tool |
|---|---|---|
| bakery (x 96): shutter painted with a rooster | dawn band: shutters open, the simit cart rolls out | Dawn → Lokum → taper |
| plane tree (x 80): the lamp hangs high in the tree | day band: awnings open, children play | Noon → Lokum → **Grandpa's pole** |
| tea house (x 66): stools stacked | sunset, blue or evening band: stools down, backgammon | taper from **Grandpa's lantern** (his evening becomes theirs) |
| fountain garden (x 54): walled, a room | blue band: pigeons home to roost, an old couple on the bench | Blue Hour → Lokum, sent **through the gap**; he lights it himself |
| gate road (x 136) | night band: hedgehogs out, akşam sefası open, cats curled | Midnight → Lokum → taper |

A wrong hour wakes the corner at that hour (hedgehogs under the market awning at noon), relit
freely. All five → `lamps_ok`. Saatli holds six hours at once: five lamps and his lantern.

**F2 · Gündöndü / Sunturn** — the rule's last act.
- With `lamps_ok`, and only then, Grandpa's lantern can be put out (`snuff_if: lamps_ok`); the
  game never prompts it. Lale stands under it. Hold E: she cups her hands and blows. His honey
  pool closes: the shop clock falls back to 5:17, the neighbour's shutters close, the akşam
  sefası shut. The tea house lamp still carries his fire.
- With his lantern out, the astrolabe turns Saatli's sky for the first time (`time_unlock`).
  She turns toward morning. As the sky reaches each lamp's hour, that lamp's shutter closes
  (latched, `flame_reach` to 0): the sky catches up with it.
- Up the tower at the first sunrise of the game (sky ≥ 06:05): she winds the clock and sets its
  hands by the sun, as he did (`clock_running`). The clock strikes and runs; its tick returns.
  Her line in the notebook: *"Bu sabah ben kurdum."*
- Free play over the whole day; the other shutters close as the sky reaches them, the tea house
  last of the evening ones at 18:47, when the real evening comes to his fire. The ring bench
  starts the credits.

**Possible encore, not v1:** where the 4 m pools would overlap, hours could blend (the director's
mixing idea), once it is a taught rule.
**Assets (≈ 1 day):** `fin_festival_lamp` (clear glass, shutter), Grandpa's pole (reuse
`prg_pole`), hedgehog, corner states from the finale's townsfolk, Lale's `blow_lantern` at
standing height.

---

## Summary

| Ch. | Puzzle | ★ needs the rule | Second answer |
|---|---|---|---|
| P | P1 Lokum'u Uyandır / Wake Lokum | — | — |
| P | **P2 Kedinin Akşam Yemeği / The Cat's Supper** | ★ Grandpa's 18:47 | walking Lokum at the pot |
| P | P3 Merdiven Altı / Under the Stairs | — (send; optional lamp) | — |
| P | P4 Saat Odası / The Clock Room | — (reward) | — |
| I | I1 Horoz / The Rooster | — (sky) | — |
| I | I2 Ateşleyici / The Burner | teaches kindling | — |
| I | **I3 Durgun Hava / The Calm** | ★ kept hour | calm at the sock · light at the bench · a taper |
| IV | IV1 Kayıkçı / The Ferry | — (sky) | — |
| IV | **IV2 Şafak Şadufu / The Dawn Shaduf** | ★ Dawn lens | Dawn taper at the farmer |
| IV | IV3 Işık Aktarması / The Light Relay | — (sky) | — |
| IX | IX1 Fenerci / The Lamplighter | the valve reads the flame's hour | — |
| IX | **IX2 Dört Saatli Sokak / The Street of Four Hours** | ★ four hours at once | any evening flame at 82 |
| IX | IX3 Dişli Takımı / The Gear Train | — | — |
| X | X1 Maymunların Takası / The Monkeys' Trade | — | — |
| X | **X2 Taş Fenerler / The Stone Lanterns** | ★ Noon lens | Noon taper (if V7 allows) |
| X | **X3 Tütsü ve Çan / Incense and Bell** | ★ kept light holds the ember | hold the ember · hold the doors |
| XII | XII1 Gelgit / The Tide | — (sky) | — |
| XII | XII2 Fener / The Lamp | Lokum lights it | — |
| XII | **XII3 Kayıp Tekne / The Lost Boat** | ★ the beam's hour | keeper's lantern · Blue Hour lens |
| F | **F1 Beş Fener / The Five Lamps** | ★ five hours, five tools | tea house: three bands |
| F | F2 Gündöndü / Sunturn | the rule's last act: put his flame out | — |
