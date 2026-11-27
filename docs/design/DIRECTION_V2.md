# Gündöndü / Sunturn — Director's brief, version 2 (binding)

Written by the creative director on 2026-11-27 after the owner's instruction of that evening:

> "Bebek oyunu gibi olmasın. Hem hikâye hem etraf yetişkinler için olacak, çünkü derin ve anlamlı bir hikâye
> ve oyun olacak. Her şeyin en iyisi, AAA."
> (It must not look like a game for small children. Story and world are for adults: a deep, meaningful story
> and game. The best of everything.)

This brief **overrides** the tone, the story frame, the character designs and the art direction of
`docs/GAME_BIBLE.md`, `docs/CHARACTERS.md`, `docs/ART_DIRECTION.md`, `docs/STYLE_DECISION.md` and
`docs/chapters/*.md` wherever they disagree with it, until those documents have been rewritten from it.
It does **not** change the mechanic (`docs/design/MECHANIC.md`), the puzzle logic of
`docs/design/CHAPTERS_V2.md`, the core architecture or the pipeline: those stand.

---

## 1. What the game is now

**An atmospheric 2.5D journey for adults about time, loss and letting go**, built on one rule:

> **Ateş, yakıldığı saati unutmaz.** — Fire does not forget the hour it was lit.

(The rule of `MECHANIC.md`, said so that it stays true when a flame is passed on: a taper lit from a lantern
carries the *same fire*, so it carries that fire's hour. A match makes new fire.)

The mechanic is not decoration on the story; it **is** the story:
- A kept light is a **memory**. It brings an hour back, with everything a place does at that hour.
- **It brings back the hour, not the person.** In grandfather's evening the stove is warm, the cat comes for
  her supper and two tea glasses stand ready — and nobody sits down. (This is rule R6.2 doing narrative work:
  people who are gone are not "of the place".)
- **Nothing grows in a kept hour.** Things that count time stand still in it (R6.7). Living inside a kept
  evening is what grief feels like.
- So the last act of the game is the one verb the player has had since the first chapter and never wanted to
  use on that flame: **söndürmek** — to put it out.

## 2. Tone

Quiet, luminous, humane. Melancholy without gloom; consolation without sweetness. The register of a good
short novel, not of a bedtime story. Death is real and is named. Humour is dry and observational (a town goes
on living: a cat, a snore behind a shutter, a baker who talks to his dough). No slapstick, no cheering, no
winks at the player. Emotionally adult, never explicit: a thoughtful twelve-year-old could play it; it is
written for their parents.

Not allowed any more: picture bubbles with icons, blushing dot-eyed faces, big heads, candy colours, toys as
a visual metaphor, "cozy" as a goal, a child as the hero, magic that fixes loss.

## 3. The story frame

**Saatli**, a small Aegean-Anatolian town with a clock tower, some decades ago: oil lamps, gas lamps, wind-up
clocks; the year is never stated.

**Grandfather** was the town's *muvakkit* — its timekeeper, the man who set the tower clock by the sun and
every watch in town by the tower. He belonged to the last generation that still knew the old hours: in the
*alaturka* reckoning the day ended at sunset, and every clock was set to twelve when the sun touched the
horizon — time belonged to a place and its light. Then time was made the same everywhere. He spent his working
life setting other people's watches to one hour, and his private life building something he never showed
anyone: a clock that would give every place its own hour back. He caught the light of twelve hours in twelve
places of the world in twelve lenses, as a young man at sea; and he gave them away again, one by one, to the
people of those places, with a promise attached to each. His notebook — *Saatler Kitabı*, the Book of Hours —
has twelve pages, a name, a place and a debt on each.

**Lale**, thirty-one. He raised her; she left at eighteen, angry at a man who knew what time it was everywhere
and never had any for her mother or for her; she did not come back while he lived. She arrives the night after
the funeral, on the last bus, before dawn. The tower clock has stopped at 05:17 because nobody wound it.
Over the workshop door his lantern is still burning: he lit it at sunset on his last evening, as he lit it at
every sunset, and none of the neighbours has had the heart to put it out. She cannot either. She takes its
fire on a taper instead, and carries his evening with her.

**Lokum** is a tortoise older than Lale's mother, grandfather's since he was a boy; a small brass candle
lantern is strapped to his shell so that he can be found in the garden after dark — the way the gardens of
Sadabad were lit in the Tulip Era, by candles on the backs of tortoises wandering among the tulips. (The
heroine's name, Lale, is the tulip. This image is the oldest thing in the design and it is ours by
inheritance: use it with dignity.) He is a real animal and behaves like one: slow, stubborn, unsentimental,
there.

**The journey.** Lale follows the notebook: to pay the twelve debts, and — though she would not say so —
to find out who he was to other people. In each place she meets the person the page names, or the one
who took their place, and one of the hours of the day. Each chapter is a short story about **one person, one
hour, and one way of living with time**; the place's lens returns to the astrolabe at its end. Version 1
tells seven of them:

| Ch. | Place, hour | The person | What it is about |
|---|---|---|---|
| P | Saatli, 05:17 (before dawn) | grandfather, absent | The rule. His evening lives under his lantern; she takes it with her instead of letting it end. |
| I | Kapadokya, 06:05 (dawn) | a balloon pilot, son of his friend | Beginning. The calm and the light never come in the same sky: you make the moment, you do not wait for it. |
| IV | Nil, 12:00 (noon) | an old shaduf farmer | Work and endurance; the hour without shadows, which hides nothing. |
| IX | Prag, 20:00 (blue hour) | the last lamplighter; a street of neighbours | Loneliness in company: people who share a street and never an hour, awake together once. |
| X | Japonya, 22:00 (evening) | a monk keeping vigil with an incense clock | Stillness — and the difference between patience and refusing to let time pass. |
| XII | Kuzey, 00:00 (midnight) | a lighthouse keeper who still lights the lamp for a boat lost long ago | Waiting. The beam brings a boat home; not the one she waits for. |
| F | Saatli, a whole day | Lale | Letting go. The town lit at five hours at once; then she puts his lantern out, lets the first sunrise come, and winds the clock herself. |

**First and last lines** (fixed): the game opens on *"Dedem kasabanın saatini kurardı."* and closes on
*"Bu sabah ben kurdum."*

**How the story is told.** No dialogue trees, no exposition, no icons over heads. Staging, light, gesture and
sound carry the scenes. Words come only from the notebook: at the start of a chapter a few lines of
grandfather's page (his voice, recorded; Turkish first, English second), at its end one line that Lale adds in
her own hand. People in the world speak in murmurs that are not subtitled, as overheard speech is.
Lokum's attention remains the hint system (`MECHANIC.md` §5.1) — as animal behaviour, never as knowledge.

**To stay clear of** (unchanged, and now easier): Michael Ende's *Momo* — our heroine is a grown woman, our
tortoise is an animal, nobody steals or hands out time, the town is not frozen (it is simply the hour before
dawn), and the ending is a renunciation, not a rescue. No "time flowers", no keeper of hours. Also clear of the
time-shift sphere games: light, not a globe.

## 4. Art direction — "Suskun dünya, konuşan ışık" (a hushed world; the light speaks)

1. **Naturalistic proportions.** People are people (about seven and a half heads), animals are animals.
   Stylisation comes from restraint — simplified surfaces, designed silhouettes, painterly materials — never
   from cartoon anatomy. Faces are real and small in frame; emotion is in posture.
2. **Real, worn materials.** Lime-washed stone, grey timber, hammered copper and brass, wool and kilim,
   terracotta, iron, glass. Everything has been used for a long time.
3. **Colour belongs to the light.** The world's own palette is low in chroma — earth, ash, bone, olive, rust —
   with a few precious cultural accents (a kilim border, a tile, Lale's tulip-red scarf). Saturated colour is
   reserved for the sky at its great hours, for fire, and for the hour-light of the mechanic. This is also
   what makes the mechanic readable: in a hushed world, a pool of rose dawn or amber evening is the loudest
   thing in the frame.
4. **Cinematic, motivated light and deep air.** One readable key; coloured shadow; practicals that glow;
   fog, dust, smoke, rain and snow as real volumes. Night is dark and legible. The hour-light's "motes" are
   what they would really be: **dust turning in a beam** — not sparkles.
5. **A film camera, not a miniature.** Side-on 2.5D with deep parallax; depth of field as a cinematographer
   would use it (the far layers soften; nothing looks like a toy on a table); 2.39:1 letterbox for the set
   pieces. Motion is smooth; the stop-motion "on twos" quantisation is retired.
6. **Lived-in, not cluttered.** Detail where life is; empty wall, empty sky and silence are allowed and wanted.
7. **Interface as an instrument.** Thin brass, engraved lines, one serif; no mascots, no rounded cartoon
   panels, no celebratory sounds.
8. **Fidelity.** The target machine has an RTX 3090 and Unreal 5 with Lumen. Assets are high-fidelity PBR
   (base colour, normal, occlusion-roughness-metallic, 2K where it shows), with budgets about ten times the
   old ones; characters are skinned meshes posed by the core. Outside generators (Tripo, at its HD setting)
   are the main source of props, animals, architecture details and character bases; code builds what code
   builds best (terrain, foliage, scatter, sky, layout) and guarantees the contract (`pipeline/cozykit`).

**What "AAA" means here, honestly.** Not the scale of a studio of hundreds. It means: the picture, the light,
the sound and the finish of the best small-team atmospheric games; no placeholder ever shown as final; every
frame composed; every sound chosen. A short game with no weak scene rather than a long one with many.

## 5. Consequences for the work (as of 2026-11-27)

- **Stands:** `MECHANIC.md` and the puzzle logic of `CHAPTERS_V2.md` (as revised by the stress pass); the core
  architecture and `CORE_DELTA.md`; the Unreal shell; the editor import; the audio pipeline; the readability
  slice as an experiment (its pictures are in the old look and are not the look of the game).
- **Retired:** the storybook / toy look of `STYLE_DECISION.md` (style B and its grafts) as the look of the
  game; rigid-part puppets with ball joints for people; picture bubbles; the "frozen town" fairy-tale frame;
  the closing line "Zaman, paylaştığın kadar senindir".
- **Rewritten next, from this brief:** `GAME_BIBLE.md`, `CHARACTERS.md`, `ART_DIRECTION.md`, the chapter
  documents (fiction and staging only; the puzzle steps stay), the UI's icon-bubble system (replaced by staging
  and the notebook), the music brief (the existing eleven pieces were written for "cozy": re-judge each).
- **Pipeline:** `pipeline/cozykit` becomes style-agnostic infrastructure with contract profiles ("storybook"
  as it was, "cinematic" for normal + ORM maps and higher budgets) and an ingest path for external GLB files;
  its storybook assets are pipeline proofs only. `TECH_SPEC.md` §6.1 (budgets, texture kinds), §6.2 (puppets →
  skinned characters driven through joint transforms) and §8 (depth of field) are to be updated when the first
  cinematic assets have been through the pipeline and the real engine.
- **Proof before production:** a second Tripo test set in this direction (a woman in travelling clothes, the
  tortoise as an animal, a house front, a wall lantern, the workshop door, a street cat, an astrolabe, a plane
  tree, a fountain, flower pots; plus rigging and one walk cycle for the character), then **one frame** —
  Saatli, 05:17, grandfather's lantern burning over the workshop door — in Blender and in the real engine.
  That frame is what the owner judges the new direction by.
