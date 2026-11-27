# Research digest: adult, emotional games that are a joy in the hand

Research scout report for the action layer, 2026-11-27. Topic: how acclaimed serious games (grief, loss,
inner life) combine their story with movement or action that is fun second by second; how they pace quiet
against intensity; how failure is handled without breaking tone; what opposes the player when nothing may be
killed; and which games are our closest neighbours now that Sunturn is "a woman, grief, time and light, with
an action layer".

Companion digests (do not repeat them): `research_feel.md` (jump/run numbers), `research_strike.md`
(pogo, strikes, combos), `research_haptics.md` (rumble), `research_worldstate.md`.

Marks used below:
- **[S]** stated by the linked source (developer, documentation, review). Links are the pages I actually
  opened or whose search abstract I read; where only the search abstract was reachable I say "(abstract)".
- **[R]** a reviewer's or critic's judgement (opinion, but useful as "what players felt").
- **[M]** from my own knowledge of the game, not re-verified tonight. Treat as likely, check before quoting.
- **[P]** my proposal for Sunturn. A starting point to test in the feel lab, not a fact.

Several primary talks (Jenova Chen's GDC 2013 "Designing Journey", Kyle Pittman, Hellblade's Unreal
interview, Arise's Unreal interview, Brothers' Giant Bomb interview) were behind a login or returned 403
tonight. I used the publicly readable write-ups and say so.

---

## 0. The ten things that matter most

1. **In emotional games, critics praise the movement and blame the combat.** The most consistent complaint
   across Tales of Kenzera: ZAU, South of Midnight, Hellblade and Neva is the same: arena fights that lock the
   exit, four or five enemy types, a three-hit combo, "repetitive", "an afterthought", "a barrier to the
   story". Ori 2's platforming is called "one of the best platformers ever made" while its combat is "not
   much fun" to some. **Build the action layer out of movement acting on the world, not out of an arena.**
   ([Push Square][kz-ps], [VGC on SoM via search][som-s], [Hellblade wiki][hb], [Inverse on Neva][neva-inv],
   [Ori WotW wiki][ori2])
2. **The best ones make an input mean something, and then change it at the story's turn.** Ico: hold a button
   to hold a hand ([GMTK via search][ico-s]). Brothers: one stick per brother; when the older brother dies
   you lose the stick you always move with ([Giant Bomb abstract][bro-s]). Celeste: after Madeline accepts
   Part of Her, the dash becomes a double dash, and the whole last chapter is the old mountain re-climbed
   "strong and free" ([GDC narrative review][cel-gnr]). Before Your Eyes: your own involuntary blink moves
   time on; "you're gonna have to blink" ([search abstract][bye-s]).
3. **Opposition without killing has a short, proven list:** the environment (wind, snow, rising water,
   collapse), the loss of a capability rather than of life (Journey's guardians tear the scarf; Sky's dark
   takes your light), pursuit you outrun (Ori's escapes, Badeline's chase), a reverse chase where *you* pursue
   (Celeste ch. 6), rhythm and choreography (Sayonara Wild Hearts), and inner states made into monsters
   (Gris, Neva, Celeste, Hellblade, Kenzera, South of Midnight). **The last one is now the most crowded
   space in the genre.**
4. **Failure that keeps the tone:** instant or near-instant respawn with no penalty (Celeste: "no penalty when
   you die; you simply restart" — [UCSD Knit abstract][cel-ucsd]); no fail states at all (Gris — [wiki][gris]);
   a diegetic correction (Prince of Persia: "Wait, what did I just say? That didn't happen." —
   [Mechner][pop]); audio that treats death→respawn as its own transition and never replays the same line
   (Inside — [MCV][inside-mcv]); a skip after a few failures with no stigma (Sayonara Wild Hearts —
   [wiki][swh]); assist options named without judgement (Celeste: "Cheat Mode" renamed "Assist Mode"
   because the first was judgmental — [Vice][cel-vice]).
5. **Never fake a permanent loss.** Hellblade told players that the rot would delete their save; it was a
   bluff. Antoniades defended it as the fear of psychosis; players who believed it found the risk
   "frustrating" ([wiki][hb]). Sunturn's tone (humane, exact) cannot afford a lie about stakes.
6. **Pacing is a sawtooth, planned for the player's feelings, not the character's.** Chen's emotional
   intensity graph mapped the *player's* intended emotion ([search abstracts][jny-s]); Celeste follows two
   intense chapters with Golden Ridge, "a respite... no explicit narrative beats" ([GDC review][cel-gnr]);
   Neva's combat lands because of its "demanding rise in tempo after lengthy exploration"
   ([Game Informer][neva-gi]). Side-scrollers make this control easier ("linear... easier to control the
   game's pacing", Nomada's technical director — [Vice][nomada]).
7. **Fair failure comes from learnable patterns, never chance.** Clair Obscur's director: no losses from
   random targeting; dodge is the forgiving option, parry the precise one, windows scale with difficulty
   ([Spilled][e33], [GamesRadar abstract][e33-s]). Limbo: the correct solution must be "fairly easy to
   execute"; deaths should teach ([Game Developer][limbo]).
8. **Keep the companion a creature, not a weapon.** Neva's wolf grows into a fighter you command, and a
   reviewer felt she became "less like a living creature and more like a tool"; when she is away "the loss
   registers as the loss of an attack" ([Inverse][neva-inv]). Lokum must never be an attack or a power-up.
9. **Unearned frustration reads as a broken game, not as grief.** Ori 1's escape sequences were the most
   criticised part ("needlessly punishing"; easy mode later added checkpoints to them) ([Ori wiki][ori1],
   [TV Tropes abstract][ori1-tt]); Kenzera's one-hit spike deaths plus "unreliable inputs" made play
   "constant exasperation" that "undercuts the emotional tone" ([Push Square][kz-ps]). Celeste's deliberate
   frustration (the Resort gauntlets) works only because respawn is instant and Assist Mode exists.
10. **The lane that is still open for us:** opposition from *time and weather acting on fire*, never from a
    creature; striking and combos aimed at *things* (bells, shutters, ice, wicks), the joy of a lamplighter's
    run; rhythm taken from each place's own clock; failure that costs *the flame you carried*, never Lale's
    life. Details in §6 and §7.

---

## 1. Pacing: alternating quiet and intensity

### What the sources say
- **Journey** — Chen drew an emotional intensity graph during conception: "not a map of a character's
  emotions, but of the player's intended emotions"; the team then produced a more detailed arc tied to
  gameplay elements per level, and wanted to "control your overall progression even though players could
  move at different speeds" [S, secondary write-ups of the GDC 2013 talk: [Destructoid abstract][jny-s],
  [GamesBeat abstract][jny-s]]. Structure is the three-act / hero's journey; the climb in snow ends with the
  traveller collapsing, then a restored flight to the summit; 3 of 25 testers cried at the end
  [S, [Journey wiki][jny]]. Prototyping of the emotion starts from music: "the most effective and powerful
  medium that can create emotion" [S, [Game Developer][jny-gd]].
- **Celeste** — chapters alternate: ch. 2 dream + chase, ch. 3 the largest difficulty spike "will
  intentionally frustrate many players", ch. 4 a meditative respite of wind with no narrative beats; the
  panic attack in the gondola is answered by a one-button breathing minigame (keep a feather aloft);
  ch. 6 is "the hardest chapter yet" yet "remarkably calm" [S, [GDC narrative review][cel-gnr]].
- **Neva** — "Side-scrollers give us a way to create a linear experience, making it easier to control the
  game's pacing"; the hardest job is "balancing the narrative, gameplay difficulty, and pacing"
  [S, [Vice interview with Nomada][nomada]]. One reviewer: the combat's rise in tempo works after long
  exploration [R, [Game Informer][neva-gi]]; another: mechanics "pop up and fizzle out" and much action is
  "too languid to elicit much response" [R, [Inverse][neva-inv]].
- **Tales of Kenzera** — long, frequent dialogue made the experience "stop-start", hard to reach flow
  [R, [Push Square][kz-ps]].
- **Sayonara Wild Hearts** — the team cut third-person exploration and slow sections for "shorter levels
  that felt arcade at heart", and dropped mechanics that "slowed the tempo" [S, [Game Developer][swh-gd]].
- **General** — the "hidden art of pacing" series frames pacing in musical terms (forte/piano, tempo),
  alternation of presence and absence (The Last Guardian separates boy and Trico to make reunions land),
  withholding information, and *not* fuelling engagement past the climax [S, [Game Developer][pacing]].

### For Sunturn [P]
- One **intensity set piece per chapter**, placed so that it ends 1-3 minutes *before* the chapter's shiver
  (`DIRECTION_V2.md` §2b). The shiver must arrive in quiet; the action is what makes the quiet audible.
  Never put action inside the shiver.
- Shape of a chapter (target, tune in play): arrival and looking (quiet, 2-4 min) → movement rising, one new
  traversal idea (4-6 min) → the puzzle that is the telling (quiet, thinking) → the set piece (60-150 s,
  highest tempo) → silence → the shiver → the line in the book. That is a sawtooth with one tall tooth.
- Across the game the tall teeth should *not* rise monotonically: P is gentle (she has no astrolabe),
  I-IX rise, **X is the stillest chapter mechanically** (it is about refusing to let time pass; give it the
  slowest, most precise movement, like Celeste's ch. 6 "hardest yet calm"), XII has the biggest set piece
  (storm, beam, the boat), F has no opposition at all until the lantern, and after it a movement *release*
  (see §3).
- Music first for each set piece (Chen), but the set piece's rhythm comes from the place (§6.6).

---

## 2. Failure, retry, checkpoints — without breaking tone

### What the sources say
| Game | How failure works | Source |
|---|---|---|
| Celeste | Instant restart of the screen, no penalty; a death counter that reads as perseverance; Assist Mode (slower game speed, infinite dashes, invincibility), renamed from "Cheat Mode", save-file icon removed as exclusionary | [UCSD abstract][cel-ucsd], [Vice][cel-vice], [Vice 2][cel-vice2], [wiki][cel-wiki] |
| Gris | No fail states at all, chosen for accessibility and found "challenging" to design around; options for harder puzzles | [wiki][gris] |
| Journey | No death; hostile stone creatures tear pieces off the scarf (less flight), the scarf is your energy | [wiki][jny], [TV Tropes abstract][jny-s2] |
| Sky | The dark (Krill) hunts light sources; in the last storm the player loses winged light and is reborn | [GDC narrative review (Sky)][sky-gnr] |
| Prince of Persia: Sands of Time | Death is narrated as the storyteller's slip: "Wait, what did I just say? That didn't happen. Let me back up a bit."; rewind came first, "to not have to die and restart so often" | [Mechner essay][pop], [search abstract][pop-s] |
| Inside / Limbo | Deaths are frequent and should teach; Inside distinguishes load from respawn with custom mix and music transitions; its audio designer is "annoyed hearing the same line or music cue over again as I die and respawn" | [Limbo GDC Europe][limbo], [MCV][inside-mcv] |
| Ori and the Blind Forest | Player-made save points (Soul Links) cost scarce energy; escapes were the hardest part, called "needlessly punishing" | [wiki][ori1] |
| Sayonara Wild Hearts | Hit → back to a checkpoint; after a few failures you may skip the section, losing only points | [wiki][swh] |
| Clair Obscur: Expedition 33 | No "frustrating deaths" from luck; patterns are learnable; parry/dodge windows grow or shrink with difficulty | [Spilled][e33], [GamesRadar abstract][e33-s] |
| Hellblade | Falls need a rapid button mash to rise, harder near death; the "rot deletes your save" threat was a bluff | [wiki][hb] |
| Tales of Kenzera | Frequent checkpoints, but one-hit spikes and boulders feel unfair "through no fault of your own" | [Push Square][kz-ps] |
| Before Your Eyes | The involuntary blink is the failure, built in: "you can hang on... but you're gonna have to blink"; a metronome warns before a blink skips a scene; a click-to-blink accessibility option | [search abstract][bye-s] |

### For Sunturn [P]
1. **Lale does not die.** A fall into a gap or water is a stumble, not a death: a short breath-and-cut
   (≤ 0.6 s black or a camera dip, no "death" animation), and she is back at the **last safe foothold**
   (Celeste-fast). No death counter, no game-over screen, no life bar.
2. **What failure costs is the flame.** If a taper or the pole's wick goes out (wind, water, a fall), the
   hour it carried is gone, and she must walk back to a burning flame to take fire again. This is the
   Journey lesson (lose a capability, not a life) bound to *our* rule, and the walk back to the source is the
   game's theme in miniature. The walk back must be short by design (≤ 15-20 s of travel in any set piece).
3. **Every flame she lit is a place to return to** — but stay clear of Candleman's "lit candles are your
   checkpoints" as a *system* (§8). Ours is the world's state, not a save mechanic: nothing is saved, the
   flame simply is still burning there.
4. **Diegetic retry for set pieces** (our answer to Prince of Persia's narrator): the book. If a set piece is
   failed, the cut back is a page-turn sound and the sentence of the book is not yet written. [P, keep it to
   sound only; no text.]
5. **Skip after five failures** of the same set piece, offered quietly in the pause menu (not a pop-up), no
   stigma, nothing lost but the pride (Sayonara). Plus an **Assist page** (slower game speed 100→50%, wider
   timing windows, wind off, "flames do not go out") named neutrally (Celeste).
6. **Audio:** separate "respawn" transitions from "load"; never replay a voiced book line or a music entrance
   after a retry; music in set pieces keeps its bar position through a retry (Inside).
7. **Never** a fake threat of permanent loss (Hellblade). Grandfather's lantern can never be lost by a
   mistake; only the player's deliberate act in F puts it out.

---

## 3. Controls that carry meaning

### What the sources say
- **Ico** — the hand-holding mechanic "grew out of wanting characters to touch rather than fight"; hold a
  button to hold a hand; Ueda cut an early combat system and many characters ("design by subtraction") and
  admits he may have gone too far; the remaining combat is called repetitive [S, [Game Developer][ueda],
  [GMTK transcript abstract][ico-s]].
- **Brothers** — one stick and one button per brother; Fares knew the control scheme and the ending from the
  start; the older brother is on the left stick, "the one players normally use", so losing it feels wrong
  [S, [Giant Bomb abstract][bro-s]].
- **Celeste** — the dash is taught by a bird when Madeline falls; the breathing minigame (one button keeps a
  feather aloft) returns at the climax and is *cut* by Badeline; after reconciliation a double dash makes
  ch. 7 "a new level of fluidity and expressiveness" [S, [GDC narrative review][cel-gnr]].
- **Gris** — she cannot jump at the start, to say "something is wrong with this girl"; powers return one by
  one (heavy stone form, constellation paths, song) [S, [wiki][gris]].
- **Arise: A Simple Story** — an old man's life after his death; left stick moves, the right stick
  fast-forwards, rewinds and freezes time in each level, every level its own version of time control
  [S, [search abstracts][arise-s]].
- **Kenzera** — two masks (sun close, moon ranged) swapped on the fly; Salim wanted combat like "a dance that
  you dance to your own tune" [S, [Xbox Wire][kz-xbox], R, [Push Square][kz-ps]].
- **Sayonara Wild Hearts** — "a directional input and a button"; features needing extra inputs were reworked
  to fit; simplicity let them avoid a tutorial for the whole game [S, [Game Developer][swh-gd],
  [Simogo][swh-sim]].

### For Sunturn [P]
- Lale's action verbs should be **the lamplighter's craft made athletic**: run, hop, vault, hang, swing on
  the pole, strike (a tap with the pole's hook or her palm), and *kindle on the move*. The emotional verbs
  already exist and must stay slow and held: **hold E to blow out**, cupped hands, the ratchet of the
  astrolabe.
- **One input, two meanings across the game:** the same button that strikes (fast, percussive, rewarded with
  hit-stop and rumble all game) is the one held to put out his lantern in F. The game teaches the thumb to
  press it hard for six chapters; at the end the thumb must press it and *hold*, softly, with no hit-stop,
  no rumble, and the player may still let go (`GAME_BIBLE.md` §7.6). This is the Brothers principle without
  copying Brothers' scheme.
- **A movement release after letting go** (Celeste's double dash principle, our form): after the lantern is
  out and the sun rises, Saatli's morning is the first place where her full move set flows without the
  weight she carried. A lighter gait, a longer run, scarf free. No new power; the *same* moves, unburdened.
  [P; must be tested so that it does not read as a reward for the death.]
- Watch the astrolabe: turning the sky with a held trigger and a stick is close to Arise's right-stick time
  scrub (§8). Keep it ratcheted (detents, the brass click per step) and bounded by the place's arc, never a
  smooth scrubbing of everything.

---

## 4. What opposes the player when nothing may be killed

### The catalogue (with who did it)
| Kind | Examples (source) | Risk for us |
|---|---|---|
| Environment: wind, snow, cold | Journey's snow ascent until collapse ([wiki][jny]); Celeste ch. 4 wind "that seems to almost want her to fail" ([GDC review][cel-gnr]) | Low. Fits every chapter. |
| Rising threat you outrun | Ori 1 Ginso: rising water chases Ori up the tree after restoring it ([Xbox Wire abstract][ori1-s]); Ori 2's "dramatic chase sequences" praised ([wiki][ori2]) | Medium: Ori's rising water is iconic. |
| Loss of a capability, not life | Journey's guardians tear the scarf ([wiki][jny]); Sky: the dark hunts light ([Sky review][sky-gnr]) | Low if the "capability" is our flame and our hour. |
| Pursuer who is a part of you | Celeste's Badeline chases with clones mirroring your inputs ([GDC review][cel-gnr]); Gris's ink creature that finally takes Gris's own form ([wiki][gris]) | **High. Crowded.** |
| Reverse chase (you pursue) | Celeste ch. 6: Madeline chases the frightened Badeline, "a reverse boss fight" ([GDC review][cel-gnr]) | Medium; the form is free, the "chase your other self" content is Celeste's. |
| Rhythm / choreography | Sayonara: timed presses to dodge, fights synced to the song; foes forgiven with a kiss at the end ([wiki][swh]) | Low if the rhythm is the place's clock. |
| Corruption cleansed, not killed | Sky burns dark plants with the candle ([Sky review][sky-gnr]); Kena cleanses corrupted spirits [M]; South of Midnight's Haints [M] | **High. Crowded**, and "burn the dark with your flame" is Sky's. |
| Sympathetic antagonist who grieves | Ori 1's Kuro lost her chicks to the Spirit Tree's light ([wiki][ori1]); Ori 2's Shriek, orphan ([wiki][ori2]) | Medium; strong, but a creature-villain is outside our "no figure" tone. |
| Puzzles under threat | Limbo's spider: unease that makes you experiment; audio cues teach ([Game Developer][limbo]) | Low, if threat is physical (fire going out). |
| Unreliable inner voices as HUD | Hellblade's Furies warn of attacks behind and grow frantic when near death ([wiki][hb]) | Not for us (no voices). The idea of a diegetic warning is free. |
| Social / no enemy at all | Journey: "Somewhere you feel very small"; killing giant monsters was dropped because "that was Shadow of the Colossus" ([Game Developer][jny-hun]) | — |

### For Sunturn: the opposition is time and weather acting on fire [P]
Nothing hostile and alive. The adversaries are physical, specific to each place, and all of them act on
**flames** (so they are our mechanic under pressure, not a bolted-on layer):
- **Wind** blows tapers out unless she shields them (turning her back, the coat, a doorway's lee). The
  shield is a held posture: you can run *or* shield, not both at full speed. Kapadokya (dawn wind before the
  calm), Kuzey (storm).
- **Water and rain** drown wicks: puddles, drips from eaves, spray. Nil (the canal), Kuzey.
- **Burn length.** A taper is a real object of finite length, visibly burning down (say 40-90 s of carry in a
  set piece [P]). It is a race you *choose* to start, and it is shown on the object, not on a HUD.
- **The place's own schedule.** Things "of the place" keep their hour: a drawbridge rises at a bell, a ferry
  leaves, shutters close, a procession crosses. The hour-light lets her hold one of them in its hour long
  enough to pass. This is opposition by time that *only exists because of our rule*.
- **Height and fragility.** Roofs, balloon rigging, a lighthouse gallery, snow cornices, the Orloj's
  mechanism — traversal set pieces where the striking verb opens the way (§5).
- **Animals** are never struck. They block and they move by their hour (a goose asleep in night-light, gulls
  rising at dawn-light, a dog that barks at a lantern). Moving them is a light puzzle, never an attack.
- **No grief monster.** Inner state shows only in her body and the camera: heavier landings in P, the
  hottest, most percussive movement in IX (her anger at its hottest per `GAME_BIBLE.md` §6), precise and
  still in X, released in F. This is the space Gris/Celeste/Hellblade/Kenzera/South of Midnight occupy with
  creatures; we occupy it with the *body* and stay clear of the creature.

---

## 5. Striking and combos in a game where nothing living is hurt [P, built on §0 lessons]

The other scouts cover strike frames, pogo and hit-stop (`research_strike.md`, `research_haptics.md`). What
this topic adds is *what the strikes are about* in an adult, grief story:

- **Strike things that answer with sound and light**: bells, chimes, gongs, cymbal-like brass lamp shades,
  shutters, frozen ropes, icicles, crates of a market, a jammed clock arm, a tarred rope cleat. Each struck
  thing should be a place's own instrument so that a combo is a *phrase of that place's music*.
- **The lamplighter's run is the combo**: kindling a row of wicks in one motion — swing, hop, touch, touch,
  touch — each catch a beat (a rising pitch, a soft rumble pulse). Chains reward flow, not damage. A broken
  chain does not punish; it just ends the phrase.
- **Pogo off brass**: lamp brackets, awning poles, the tops of street lamps. Keep it tied to fixtures a
  lamplighter really climbs (ladders, brackets, the pole as a vault).
- **The hour as a combo modifier**: things in a different hour-light behave differently when struck (a bell
  in a midnight pool is muffled with snow; in noon-light it rings dry). This is where the action layer and
  `MECHANIC.md` become one system instead of two.
- **No arenas, no locked doors, no waves.** The universal complaint about our neighbours (§0.1).

---

## 6. Lessons per game, in short

### 6.1 Celeste (Extremely OK Games, 2018)
Mental health climb; Badeline personifies anxiety; chases with input-mirroring clones; breathing minigame;
reverse chase; double dash after reconciliation; Farewell (ch. 9) is about Granny's death and Madeline
chasing a bird she believes is Granny before freeing it [S, [GDC review][cel-gnr], [wiki][cel-wiki]].
Lesson: story beats *change the controls*. Assist Mode without stigma. Critic note: one reviewer said it
"works better as a game than as a thought-provoking exploration of mental illness" [R, [wiki][cel-wiki]].

### 6.2 Gris (Nomada, 2018) and Neva (Nomada, 2024)
Gris: wordless grief, no fail states, abilities as colours return; ink creature that ends as a monstrous
Gris; IGN 6.5, EGM "straightforward, often derivative platformer" [S/R, [wiki][gris]].
Neva: Alba and a wolf cub in a dying world; one-button three-hit combo plus dodge; consecutive hits heal;
inky enemies; "light and responsive" [S/R, [GI][neva-gi], [Inverse][neva-inv]]. Neva added combat as "a
step up... learn the most common paradigms of classic video games" and "to protect and defend Neva"
[S, [Vice][nomada]]. Split reception (GI positive; Inverse 6/10: combat "decent but uninspired... grows
stale quickly", companion became "a tool").
Lesson: when a contemplative studio adds combat, the combat is judged against action games and usually
loses; the companion must not become a weapon.

### 6.3 Journey (thatgamecompany, 2012) and Sky (2019)
Journey: no death; scarf as flight energy, torn by guardians; collapse in the snow, restored flight; player
intensity graph; 3 of 25 testers cried [S, [wiki][jny]]. Sky: you carry a candle and light the fallen
spirits; candles are the currency of giving; dark plants burned away; Krill hunt light; a final storm costs
your light and you are reborn [S, [Sky GDC narrative review][sky-gnr], [search abstract][sky-s]].
Lesson: losing a *capability* (scarf, light) is a non-lethal consequence that reads as weight.
**Sky is our closest neighbour on "carry a flame and give it"** (§8).

### 6.4 Ori and the Blind Forest / Will of the Wisps (Moon Studios, 2015 / 2020)
Opening: Naru dies of starvation, Ori orphaned; Kuro's grief for her burnt chicks; player-made Soul Links;
escapes (Ginso's rising water) hardest and most criticised [S/R, [wiki][ori1], [Xbox Wire abstract][ori1-s]].
Sequel: combat rebuilt to be "far more engaging", movement tuned "as fun and satisfying as possible"
[S, [Game Developer Q&A][ori2-gd]]; platforming praised, combat mixed [R, [wiki][ori2]]. Postmortem: story
told "purely through animation and music"; a prototype that felt "better than even Super Meat Boy" within
weeks [S, [postmortem][ori-pm]].
Lesson: escapes are the most memorable *and* the most hated beats; they need short checkpoints.

### 6.5 Hellblade (Ninja Theory, 2017)
Psychosis; binaural voices that warn of attacks and grow frantic near death; focus dissolves shadow
enemies; the save-deletion bluff [S, [wiki][hb]]. Combat called repetitive, few enemy types [R].
Lesson: a diegetic warning channel is powerful; lying about stakes is not.

### 6.6 Sayonara Wild Hearts (Simogo, 2019)
Heartbreak told as a pop album; direction + one button; skip after a few failures; foes forgiven at the end
[S, [wiki][swh], [Game Developer][swh-gd], [Simogo][swh-sim]]. Lesson: rhythm is opposition without
killing, and a song is a perfect length for a set piece. **For us:** each place already has a rhythm
(Orloj's procession of figures, the shaduf's swing, the incense clock's marks, the lighthouse lens's
rotation, Saatli's absent tick). Time the set pieces to *those*, not to a score.

### 6.7 Tales of Kenzera: ZAU (Surgent, 2024) and South of Midnight (Compulsion, 2025)
Kenzera: grief for a father; sun and moon masks; Salim: "a dance that you dance to your own tune"
[S, [Xbox Wire][kz-xbox]]; reviewers: story strong, combat in locked identical arenas "an afterthought",
"stop-start" pacing, spike deaths [R, [Push Square][kz-ps], [search abstracts][kz-s]].
South of Midnight: Southern Gothic, Hazel the weaver confronts Haints (traumas as monsters) [M]; reviewers:
4-5 enemy types, arenas that lock, combat "the weakest part" while the world and music are praised
[R, [search abstracts][som-s]].
Lesson: the exact failure mode we must avoid.

### 6.8 Prince of Persia: The Sands of Time (Ubisoft Montreal, 2003)
Rewind came first, "to not have to die and restart so often"; the narrator corrects himself on death;
"Give the story's best moments to the player, and he'll never forget them" [S, [Mechner][pop]].
Lesson: failure can be told inside the fiction.

### 6.9 Limbo / Inside (Playdead, 2010 / 2016)
Limbo: "we wanted the player to die a lot"; deaths teach; start devious, then befriend the player with clues;
the right solution easy to execute [S, [Game Developer][limbo]]. Inside: custom death→respawn transitions
[S, [MCV][inside-mcv]]. Lesson for us: borrow the audio discipline, not the deaths.

### 6.10 Brothers (Starbreeze, 2013), Ico (Team Ico, 2001), Before Your Eyes (GoodbyeWorld, 2021)
The control is the meaning (§3) [S, [Giant Bomb abstract][bro-s], [Ueda][ueda], [BYE abstract][bye-s]].

### 6.11 Arise: A Simple Story (Piccolo, 2019)
An old man's life after his death; right stick scrubs time; wordless [S, [search abstracts][arise-s]].
Lesson and warning: see §8.

### 6.12 Spiritfarer (Thunder Lotus, 2020)
Ferrying the dead; hugs as care mechanics; the Everdoor bridge where spirits depart, "neither frightening nor
too whimsical"; death "in a cozy and wholesome way" [S, [Game Developer][sf]]. Lesson: a mechanic of care
(the hug) carries more than a mechanic of force. (Cozy is not our register.)

### 6.13 Clair Obscur: Expedition 33 (Sandfall, 2025)
Turn-based with real-time parry/dodge/jump on every enemy attack; windows by difficulty; no luck-based
deaths [S, [Spilled][e33], [GamesRadar abstract][e33-s]]. Its story is about loss in a family [M].
Lesson: a precise, learnable defensive rhythm is what makes action feel *masterable*.

### 6.14 Candleman (Spotlightor, 2016/2017)
A candle with 10 s of total burn per level; lights other candles that then act as checkpoints; tense
[S/R, [search abstracts][candle-s]]. Lesson and warning: see §8.

---

## 7. How the best ones avoid "bolted on" (synthesis)
1. **The action verb is the story's verb.** Celeste climbs; Sayonara rides the song; Ico holds a hand. Our
   verb is *carrying fire*. Every athletic move must be in service of carrying, giving or keeping fire, or
   of ringing a place's instruments.
2. **Opposition comes from the world's own logic**, so it never needs a cutscene to justify it.
3. **Escalation by recombination, not by enemy count** (the inverse of Kenzera/South of Midnight).
4. **The emotional climax changes the controls** (Brothers, Celeste); it does not add a boss.
5. **Failure is fast, fair and in-fiction**, and the threat is never a lie.
6. **Quiet is designed as carefully as intensity** (Celeste's Golden Ridge; Journey's graph).

---

## 8. Neighbours: who sits close, what exactly they do, how we stand apart

| Game | What it does that is close to us | Stand apart by |
|---|---|---|
| **Sky: Children of the Light** (tgc 2019) | You carry a candle, light the fallen spirits' flames, give candles to others; the dark is burned away; Krill hunt light; final storm costs your light | No currency of light, no burning the dark, no light-hunting creature. Our flame carries an *hour*; passing fire passes time, not goodwill. Never market on "share your light". |
| **Candleman** (2016) | A candle-being with a 10-second burn budget lights other candles that become checkpoints | No global burn meter; burn length is a physical taper you choose to light. Our lit flames are world state, not a checkpoint system. The protagonist is a woman, not a flame. |
| **The Last Campfire** (Hello Games 2020) | A lost ember helps other "forlorn" embers find hope; melancholy puzzle adventure about life, death, loneliness [S, [Shacknews][lc], [Engadget][lc2]; details M] | No embers-as-characters, no rescuing lost souls, no hope restored by lighting. |
| **Arise: A Simple Story** (2019) | Wordless grief of an old man after his death; right stick scrubs time across a level | Time is never scrubbed globally; the sky turns in detents within an arc; *flames* keep hours; our traveller is young and alive, the dead man is never shown. |
| **Celeste** (+ Farewell) | A young woman, grief for a grandmother, a bird, an inner double who chases; precise platforming with instant retry | No double, no chase by herself, no bird as soul; no assist-dash mechanics; precision is gentler (an adult body, `research_feel.md`). |
| **Gris** | Wordless grief, a young woman, abilities return with colours; ink creature | Colour returns through *hours of light*, never as emotion stages; no creature; we have fail-*free* stumbles but real pressure (§4). |
| **Neva** | Grief/parenthood, woman + animal companion in a dying world; light combat | Lokum never fights, never grows into power, is never commanded in action; no inky enemies. |
| **Ori 1 & 2** | Orphan's grief, light vs Decay, sympathetic grieving antagonists, escapes from rising water | No light-vs-corruption, no Bash-off-lanterns signature, no rising-water escape; no antagonists. |
| **Journey** | Wordless pilgrimage; danger that takes capability not life; collapse and rebirth near the summit | No desert pilgrimage, no flight scarf; our loss is a flame, our "collapse" is an act of letting go. |
| **Hellblade** | Grief and psychosis; voices; darkness that rots | No voices, no rot, no fake stakes. |
| **Tales of Kenzera: ZAU** | Grief for a father, metroidvania combat with two masks | No masks, no arenas, no bargain with death; the dead are never brought back. |
| **South of Midnight** | Woman protagonist, Southern Gothic, weaving, traumas as monsters to confront | No monsters of trauma; craft verbs are lamplighting, not weaving. |
| **Prince of Persia: Sands of Time** | Time manipulation, rewind | No rewind; our time is local to fire. |
| **Braid** (already listed in `MECHANIC.md` §9) | Time mechanics as emotional framing | Time's speed never changes. |
| **Spiritfarer** | Death, care mechanics, ferrying the dead, a departure bridge | No ferrying spirits; the dead do not appear. |
| **Before Your Eyes** | Grief; an involuntary input moves time on | We use a *voluntary* held input to let go, and the player may still release it. |
| **Brothers / Ico** | Meaning through a held or a lost input | Our held input is snuffing a flame, not holding a hand; no lost-stick trick. |
| **Unravel** (Coldwood 2016) | 2.5D physics platformer through a grandmother's family memories [S, [search abstracts][unr-s]] | No memory vignettes, no thread-tether traversal; the house is never entered. |
| **Sayonara Wild Hearts** | Heartbreak as rhythm action; foes forgiven | No neon pop, no masks/tarot; rhythm is each place's real clock. |
| **Old Man's Journey**, **Edith Finch**, **Gone Home** | Already listed in `GAME_BIBLE.md` §11 | — |

**The one-line position:** *a grown woman's grief carried as fire across real places, where the only
adversary is time and weather acting on the flame, and the hands that strike bells all game are the hands
that, at the end, put one flame out.* No neighbour above combines (a) local hours carried by fire, (b) no
creature-adversary at all, (c) action aimed at instruments of the place, (d) a held, gentle final input
that the whole action layer has trained in the opposite direction.

---

## 9. Concrete handoffs for tonight

**Designer**
- Write one set piece per chapter as "flame under pressure": I wind on the balloon rigging; IV canal spray
  and the noon shadowless race of the shaduf rhythm; IX the Orloj's hourly procession as the beat of a
  rooftop lamp run; X snow cornices and the incense clock's marks (precise, slow); XII storm on the pier,
  shielding the taper to the lighthouse; F none until the lantern.
- Keep each set piece 60-150 s, ending 1-3 min before the shiver.
- Name the struck instruments per place (bells, brass shades, shutters, chimes, a ship's bell).

**Engineer (core, 120 Hz)**
- `stumble`: fall/drown → ≤ 72 steps (0.6 s) cut → respawn at last safe foothold (store per contact with
  ground flagged `safe`). No death state.
- `flame_out(reason)` events for tapers/pole: wind (exposure × gust, reduced when `shielding`), water
  (contact), burn-down (length per step). Each emits a feedback event (rumble/audio) on the existing channel.
- `set_piece_retry_count` per set piece; after 5, expose a skip flag to the UI (pause menu only).
- Assist settings as core config: `game_speed` (0.5-1.0), `timing_window_scale`, `wind_off`,
  `flames_never_out`. All deterministic, replayable in `st_sim`.
- Audio commands distinguish `respawn` from `load`; voiced book lines never re-trigger on respawn.

---

## Sources (opened or read tonight)

[cel-gnr]: https://media.gdcvault.com/gdc2023/GNR/Will+Farhat+Game+Narrative+Review.pdf "GDC 2023 Game Narrative Review: Celeste (Will Farhat) — full text read"
[cel-vice]: https://www.vice.com/en/article/celeste-difficulty-assist-mode "Vice: Celeste difficulty and Assist Mode"
[cel-vice2]: https://www.vice.com/en/article/celeste-assist-mode-change-and-accessibility "Vice: Assist Mode change (abstract)"
[cel-ucsd]: https://knit.ucsd.edu/audiovisual/?p=45 "UCSD Knit on Celeste's death counter (abstract)"
[cel-wiki]: https://en.wikipedia.org/wiki/Celeste_(video_game) "Wikipedia: Celeste"
[gris]: https://en.wikipedia.org/wiki/Gris "Wikipedia: Gris"
[nomada]: https://www.vice.com/en/article/nomada-studio-lets-me-in-to-learn-how-gris-and-neva-deliver-a-beautiful-and-touching-message-interview "Vice: interview with Nomada Studio"
[neva-gi]: https://www.gameinformer.com/review/neva/a-memorable-tale-of-a-woman-and-her-dog "Game Informer: Neva review"
[neva-inv]: https://inverse.com/gaming/neva-nomada-studio-review "Inverse: Neva review"
[jny]: https://en.wikipedia.org/wiki/Journey_(2012_video_game) "Wikipedia: Journey"
[jny-gd]: https://gamedeveloper.com/audio/video-designing-a-new-emotional-experience-in-i-journey-i- "Game Developer: Designing a new emotional experience in Journey (summary of GDC 2013)"
[jny-hun]: https://www.gamedeveloper.com/game-platforms/in-depth-hunicke-and-chen-talk-tgc-s-intriguing-new-i-journey-i- "Game Developer: Hunicke and Chen on Journey"
[jny-s]: https://www.destructoid.com/journey-inspired-by-world-of-warcraft-loneliness/ "Destructoid notes on Chen's GDC talk (abstract; page 403)"
[jny-s2]: https://tvtropes.org/pmwiki/pmwiki.php/Videogame/Journey "TV Tropes: Journey (abstract)"
[sky-gnr]: https://media.gdcvault.com/gdc2024/GNR/Papers/SamanthaKhan_GDC_Narrative_Review.pdf "GDC 2024 Game Narrative Review: Sky (Samantha Khan) — text read"
[sky-s]: https://developer.apple.com/news/?id=zm47it7t "Apple: Behind the Design: Sky (abstract)"
[ori1]: https://en.wikipedia.org/wiki/Ori_and_the_Blind_Forest "Wikipedia: Ori and the Blind Forest"
[ori1-s]: https://news.xbox.com/en-us/2014/08/14/gamescom-ori-preview/ "Xbox Wire: Ori gamescom preview (abstract)"
[ori1-tt]: https://tvtropes.org/pmwiki/pmwiki.php/VideoGame/OriAndTheBlindForest "TV Tropes: Ori (abstract)"
[ori-pm]: https://gamedeveloper.com/audio/postmortem-moon-studios-heartfelt-i-ori-and-the-blind-forest-i- "Game Developer: Ori postmortem"
[ori2]: https://en.wikipedia.org/wiki/Ori_and_the_Will_of_the_Wisps "Wikipedia: Ori and the Will of the Wisps"
[ori2-gd]: https://www.gamedeveloper.com/design/q-a-designing-the-gorgeous-metroidvania-i-ori-and-the-will-of-the-wisps-i- "Game Developer: Q&A designing Ori and the Will of the Wisps"
[hb]: https://en.wikipedia.org/wiki/Hellblade:_Senua%27s_Sacrifice "Wikipedia: Hellblade"
[limbo]: https://www.gamedeveloper.com/game-platforms/gdc-europe-i-limbo-i-s-carlsen-on-making-players-your-worst-enemy-and-your-best-friend "Game Developer: Carlsen at GDC Europe on Limbo"
[inside-mcv]: https://www.mcvuk.com/heard-about-how-playdead-used-a-real-human-skull-for-insides-audio/ "MCV: Inside's audio"
[pop]: https://electronicbookreview.com/essay/the-sands-of-time-crafting-a-video-game-story/ "Jordan Mechner: The Sands of Time, crafting a video game story"
[pop-s]: https://news.ubisoft.com/en-gb/article/3oAqiLg5k7GazIw5OWYTO2/prince-of-persia-creating-the-sands-of-time-trilogy "Ubisoft: creating the Sands of Time trilogy (abstract)"
[swh]: https://en.wikipedia.org/wiki/Sayonara_Wild_Hearts "Wikipedia: Sayonara Wild Hearts"
[swh-gd]: https://www.gamedeveloper.com/design/paring-down-the-elegant-control-scheme-of-i-sayonara-wild-hearts-i- "Game Developer: paring down Sayonara Wild Hearts' controls"
[swh-sim]: https://www.simogo.com/sayonara-wild-hearts/ "Simogo: Sayonara Wild Hearts (abstract)"
[kz-ps]: https://www.pushsquare.com/reviews/ps5/tales-of-kenzera-zau "Push Square: Tales of Kenzera review"
[kz-xbox]: https://news.xbox.com/en-us/2024/04/12/grief-and-love-of-games-centerpiece-of-tales-of-kenzera-zau/ "Xbox Wire: Abubakar Salim on Kenzera"
[kz-s]: https://videogames.si.com/reviews/tales-of-kenzera-zau-review "Kenzera reviews (search abstracts incl. VGC, Gamingbolt, Gamereactor, GameSpot)"
[som-s]: https://www.videogameschronicle.com/review/south-of-midnight-review/ "South of Midnight reviews (search abstracts: VGC, Windows Central, Inverse, PC Gamer, Empire, Game Informer)"
[e33]: https://spilled.gg/clair-obscur-expedition-33-director-combat-system-frustrating-deaths-patterns-random-chance "Spilled: Clair Obscur combat and frustrating deaths"
[e33-s]: https://gamesradar.com/games/rpg/clair-obscur-expedition-33-creative-director-put-parrying-in-his-turn-based-rpg-after-playing-sekiro-and-thinking-why-cant-i-parry-in-my-game "GamesRadar: Broche on parry (abstract)"
[ueda]: https://gamedeveloper.com/design/-i-ico-i-creator-ueda-on-his-design-ethos-and-development-style "Game Developer: Ueda on his design ethos"
[ico-s]: https://amara.org/subtitles/RzpUvbByVapH/en/2/download/Ico%20and%20Design%20by%20Subtraction%20%20Game%20Designer%20Philosophy.en.txt "GMTK: Ico and design by subtraction (transcript, abstract)"
[bro-s]: https://giantbomb.com/articles/a-tale-of-one-game/1100-4736/ "Giant Bomb: Josef Fares interview (abstract; page 403)"
[bye-s]: https://gamedeveloper.com/design/gone-before-you-blink-the-webcam-driven-gameplay-of-before-your-eyes "Game Developer: Before Your Eyes webcam gameplay (abstract)"
[arise-s]: https://www.unrealengine.com/en-US/developer-interviews/arise-a-simple-story-uses-its-art-direction-to-tie-its-story-and-gameplay-together "Unreal: Arise interview (abstract; page 403) + Inverse review abstract"
[sf]: https://gamedeveloper.com/design/inside-the-thoughtful-design-of-thunder-lotus-i-spiritfarer-i- "Game Developer: the thoughtful design of Spiritfarer"
[candle-s]: https://techraptor.net/content/candleman-complete-journey-review "Candleman reviews (search abstracts: TechRaptor, Common Sense Media, Destructoid, Wikipedia)"
[lc]: https://shacknews.com/article/120147/the-last-campfire-review-waning-light "Shacknews: The Last Campfire review (abstract)"
[lc2]: https://www.engadget.com/the-last-campfire-review-hello-games-190059178.html "Engadget: The Last Campfire review (abstract)"
[unr-s]: https://www.thesixthaxis.com/2016/02/03/interview-martin-sahlin-on-yarny-the-design-the-music-of-unravel/ "Unravel: Sahlin interviews (abstracts)"
[pacing]: https://www.gamedeveloper.com/design/putting-into-play-the-hidden-art-of-pacing-3-3- "Game Developer: the hidden art of pacing (3/3)"

Plain list (for copying): GDC Celeste narrative review; GDC Sky narrative review; Vice ×3; Wikipedia (Celeste,
Gris, Journey, Ori ×2, Hellblade, Sayonara Wild Hearts); Game Informer Neva; Inverse Neva; Game Developer
(Journey ×2, Ori ×2, Limbo, Sayonara, Ueda, Spiritfarer, pacing); MCV Inside; Mechner essay; Push Square
Kenzera; Xbox Wire Kenzera; Spilled Clair Obscur.

## Honest gaps
- I could not open Chen's GDC 2013 talk, the Giant Bomb Fares interview, the Arise and Hellblade Unreal
  interviews (403). Their claims here rest on readable write-ups or search abstracts and are marked.
- Details of Kena, South of Midnight's Haints, The Last Campfire and Clair Obscur's story are from memory [M].
- I have not played any of these tonight; "what players felt" comes from reviews, not from forum threads
  (Reddit was not reachable through the tools I tried). Treat reception as critics' reception.
- All numbers marked [P] are starting values for the feel lab, not sourced facts.
