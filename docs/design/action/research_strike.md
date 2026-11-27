# Research: striking, bouncing and combos without ordinary combat

Scout report for the action layer of Gündöndü / Sunturn (2026-11-27). Topic: hitting things as traversal and
rhythm rather than killing — pogo strikes, launches and redirects, hit-to-keep-speed, chain and combo systems,
rhythm-action, tool traversal, non-violent action, and games where lighting lamps is itself the action.

**How to read this.** Every claim carries a link. Three grades of evidence are marked:
- **[P]** read on a primary or official page (developer's own article, interview, official support page, platform docs);
- **[S]** read on a secondary page (wiki, review, critic article) that I fetched;
- **[snip]** only seen in a search-result summary; the page itself could not be fetched (403/402). Treat as
  likely, not certain. Numbers marked [snip] must be checked before anyone tunes to them.

Frame numbers from 60 fps games are converted to our core's **120 steps per second** (1 frame at 60 fps = 2 steps).
Several pages that I wanted (Hollow Knight wiki, Pizza Tower wiki, THPS wiki, Unreal Engine interviews, StrategyWiki,
speedrun.com) refused automated fetching; where that matters it is said.

Sections 1–8 are what the sources say. Section 9 is the scout's synthesis for *our* game, clearly marked as
proposals, not decisions.

---

## 1. Forgiveness: the invisible layer that makes every strike feel fair

### 1.1 Celeste — "everything is fudged a tiny bit in the player's favour"
Source: Maddy Thorson, *Celeste & Forgiveness* [P] — https://maddymakesgames.com/articles/celeste_and_forgiveness/index.html

Ten mechanics, quoted rules:
| Mechanic | Rule | Number given |
|---|---|---|
| Coyote time | can still jump a short time after leaving a ledge | not given in article; fan wiki says **5 frames** [snip] (= 10 steps, 83 ms) — https://gamerant.com/celeste-coyote-time-mechanic-platforming-impact-hidden-mechanics/ |
| Jump buffering | jump pressed shortly before landing fires on the landing frame | not given |
| Halved gravity at apex | holding jump at the peak **halves gravity** — extra hang time "simply feels good" | ×0.5 |
| Jump corner correction | head hits a corner → nudged sideways around it | not given |
| Dash corner correction | sideways dash clipping a ledge pops you onto it | not given |
| Semi-solid pop | dash sideways through a one-way platform pops you up onto it | — |
| Lift momentum storage | jumping off a moving platform keeps its momentum "a few frames" after it stops | — |
| Wide wall-jump | wall jump works from **2 px** away (¼ tile in a 320×180 game) | 2 px |
| Super wall-jump | up-dash wall jumps reach about **5 px** ("I think") | ~5 px |
| Stamina refund | pressing away just after an upward climb-jump refunds stamina | — |

Why it matters to us: the action layer only feels wonderful if *every* contact test is generous in the
player's favour. These are cheap to do in a deterministic core (all are timers in steps and tolerance widths).

### 1.2 Celeste — refills turn hazards into routes
Source: ludo.guide [S] — https://www.ludo.guide/guide/celeste/dash-refills-resets
The dash refreshes on **touching ground**, on **touching a refill crystal**, and on **screen transitions**.
Hair colour shows how many dashes remain (the state is read off the body, not a UI meter). A refill crystal
placed mid-air is the simplest possible "hit target to keep flowing": touching it resets your one air move.

---

## 2. Downward strikes that bounce (pogo)

### 2.1 DuckTales (Capcom, 1989) — the ancestor
Source: Wikipedia [S] — https://en.wikipedia.org/wiki/DuckTales_(video_game)
Scrooge, while airborne, bounces on his cane like a pogo stick: strikes enemies from above, reaches higher
places, crosses dangerous ground. In DuckTales you can keep bouncing everywhere.

### 2.2 Shovel Knight — the pogo made *intentional*
Source: Game Informer interview with Sean Velasco and Nick Wozniak [P] — https://www.gameinformer.com/b/features/archive/2014/07/29/shovel-knight-devs-discuss-co-op-pogo-jumping-and-beyond.aspx
- Origin: Zelda II's down-thrust; "the quintessential attack… like a Mario jump, it's a stab."
- Two deliberate differences from DuckTales: **you cannot bounce on just anything**, and **you cannot cancel the
  bounce early**. Result: "more combat-focused… more intentional."
- Bouncing has a cost: "If you bounce and there's spikes above you, then you're going to get hit and die."
- Level design consequence: checkpoints were put *overhead* so the player cannot break them by accident with a
  casual strike while walking by — i.e. strikable things were placed so that hitting them is always a choice.

### 2.3 Hollow Knight / Silksong — pogo on hazards, and what a changed angle costs
- Hollow Knight: a midair down-slash on **enemies, spikes and some environmental objects** bounces the Knight
  [snip] — https://hollowknight.wiki/w/Old_Nail (the wiki refused fetching; seen in search summary). The big
  idea: *hazards become stepping stones*. Thorns that would hurt you are, struck from above, a spring.
- Silksong changed the default down-attack to a **45° diagonal dive**. A successful hit flips Hornet upward like
  the old pogo. Players who had learned the straight pogo dived into spike pits misjudging the angle; you can no
  longer simply pogo off a threat directly below you. The game offers a crest (equipment) that restores the
  straight down-strike. [S] — https://www.pcgamesn.com/hollow-knight-silksong/diagonal-dive-attack
- Lesson: **the pogo's readability is its straightness.** Straight down = "the thing under me". An angle makes
  the player solve geometry at speed, which is the frustration.
- On the hardest pogo/saw gauntlets (White Palace, Path of Pain), defenders say they are fair because each section
  "requires precise, perfect skill, but never luck" and checkpoints limit friction [S] — https://kotaku.com/actually-hollow-knights-tough-platforming-is-fantastic-1828083302 ;
  critics on Steam say Path of Pain becomes frustrating in its second half because a failure restarts the whole
  circuit [snip] — https://steamcommunity.com/app/367520/discussions/0/4520010286981076055 .
  Lesson: **long chains with no mid-chain checkpoint turn delight into grind.**

### 2.4 Ori and the Blind Forest — Stomp and Charge Jump
Source: Speed Demos Archive knowledge base [S] — https://kb.speeddemosarchive.com/Ori/Skills_and_Abilities
- **Stomp**: slam down from midair; wind-up, then falls *faster than gravity*; breaks certain barriers; reflects
  projectiles. Releasing down early aborts the slam but **keeps the fall speed** (an expert cancel).
- **Charge Jump**: hold **0.5 s**, then jump — much higher, passes through barriers.
- **Double jump**: second jump ≈ **+50 % height, +100 % distance**; restored by wall contact.

---

## 3. Strikes that redirect or launch

### 3.1 Ori — Bash (the most-loved traversal strike of its generation)
Sources: SDA wiki [S] — https://kb.speeddemosarchive.com/Ori/Skills_and_Abilities ; Game Informer preview [snip] —
https://www.gameinformer.com/games/ori_and_the_blind_forest/b/pc/archive/2014/12/22/a-multinational-team-bands-together-to-create-ori-and-the-blind-forest.aspx
- Grab an enemy or a projectile, even in midair; Ori is propelled one way, **the target flies the opposite way**.
- **"Certain environmental objects (lanterns and brambles, for example) can also be used to Bash."** — a lantern
  as a launch point is already a known image; we must not copy Bash's look (aim arrow, freeze, the lantern-grab).
- Redirected projectiles can hit their shooter. Level puzzles: throw enemies into traps, bash projectiles to
  reach high ledges. Preview called it "easy to time and fun to use".
- Widely reported, **not confirmed by a page I could read**: time nearly freezes while you choose the direction.

### 3.2 The Pathless — hit targets to keep speed (closest neighbour to what we want)
Sources: Wccftech review [S] — https://wccftech.com/review/the-pathless-trail-worth-sticking-to/ ; DualShockers,
Backloggd, Slant, Destructoid via search [snip] — https://www.dualshockers.com/the-pathless-review/ ,
https://backloggd.com/reviews/everyone/eternity/liked/the-pathless/ , https://www.slantmagazine.com/games/the-pathless-review/
- The world is strewn with floating eye-shaped **talismans**. Shooting one **refills part of the running gauge and
  gives a burst of forward speed**. Keep shooting → dash almost non-stop.
- **Aiming is automatic**: you hold ~1 s to draw and release; *timing* is the skill, not the reticle. DualSense
  adaptive triggers make the draw feel good.
- **Lighting is the progression**: lighting three obelisks in a region opens the region's confrontation.
- Bosses are corrupted spirits; the story frames them as **freed**, the land turns vibrant once freed; **you cannot
  die** — too many hits only knock you out of the arena.
- Criticism: places with **no talismans** stall the loop; talisman-boosted jumps and normal jumps "don't combine
  well" in shrine puzzles; plateaus gate momentum; repetition of obelisk tasks by the third region.
- Lesson: **"hit a target → keep speed" is wonderful only where targets are dense enough**; when the space
  switches to puzzle mode the action verb goes dead. Design both modes to use the same verb.

---

## 4. Chain and combo systems: how they start, grow, bank and break

### 4.1 Tony Hawk's Pro Skater (1999–) — the template
Sources: Activision support, *Scoring and Combos* [P] — https://support.activision.com/tony-hawks-pro-skater-1-2/articles/tony-hawks-pro-skater-1-2-scoring-and-combos ;
Wikipedia THPS2 [S] — https://en.wikipedia.org/wiki/Tony_Hawk%27s_Pro_Skater_2 ; special-meter detail [snip] — https://blog.hyperx.com/article/10847/how-to-use-specials-in-tony-hawks-pro-skater-1-2
- **Start**: any trick. **Grow**: "The more tricks you add before you put your board down, the higher your score
  multiplier gets." Gaps and spins also add to the multiplier.
- **Score = (sum of trick values) × (count of elements)** in principle; **repeating a trick in the same combo
  lowers that trick's value** (rate not published).
- **Link**: the *manual* (THPS2) lets you keep a combo going across flat ground — "the addition of the manual is what
  let players link tricks together". Manual is held by a **balance meter** (a needle you keep centred).
  Revert (THPS3) links vert landings into manuals.
- **Bank**: the combo is scored when you land clean and stop linking. **Break**: a bail (fall) — you get nothing.
- **Special meter**: scoring fills it; full → special tricks and higher top speed; it slowly drains; a bail
  empties it [snip].
- Reception: Metacritic 98; reviewers credited **control responsiveness** first [S]. The physics were deliberately
  loosened: high jumps, long grinds.
- Why it is fun: **risk accumulates visibly** (a growing number you have not yet banked), and the player chooses
  when to cash out. The balance needle makes the risk *physical*.

### 4.2 OlliOlli (Roll7) — timing grades inside a combo
Source: Roll7 on the PlayStation Blog [P] — https://blog.playstation.com/?p=123751 ; OlliOlli World guides [snip] — https://www.gamesradar.com/olliolli-world-tips
- **A perfect grind adds +2 to the multiplier; a standard grind adds +1.** A perfect grind also gives a small
  **speed boost** that some gaps require. Repeating tricks lowers their points. Splitting one long grind into two
  with a trick between them scores more. Audio cues for jump/grind/land help timing.
- Lesson: **the same input has two outcomes, ordinary and perfect**; perfect adds both reward and speed. Nobody is
  punished for ordinary.

### 4.3 Pizza Tower — a timer that rewards relentlessness
Sources: Wikipedia [S] — https://en.wikipedia.org/wiki/Pizza_Tower ; developer article [P] —
https://gamedeveloper.com/design/how-speedy-implementation-high-paced-platformer-pizza-tower ; fandom/TCRF [snip] — https://pizzatower.fandom.com/wiki/Combo , https://tcrf.net/Pizza_Tower/Heat_Meter
- Combo **starts** by defeating an enemy; a timer of **7 s** (Wikipedia; fandom says **6 s** — version difference)
  that pickups refill (small items **+1 s**, some refill fully) [snip]. Hitting an obstacle **−2 s** (fandom: −2.5 s).
- **No health, no death** outside bosses and the escape: the combo *is* the stakes. P rank requires one
  uninterrupted combo through a second lap.
- The dash has **three uncapped speed tiers**; every move is designed to *flow back into the dash* (ground-pound a
  slope → dash; cancel super jump → dash; wall climb keeps speed). An early version that only gained speed
  downhill "was not fun" and was removed. [P]
- The developer admits the rank screens are "too mean for some people". [P]
- Lesson: **every state must exit into the fast state.** A move that ends in standing still kills flow.

### 4.4 Dustforce — combo as cleaning (non-lethal "enemies")
Sources: Game Developer analysis [S] — https://gamedeveloper.com/design/speed-cleaning-an-analysis-of-dustforce ; Wikipedia [snip] — https://en.wikipedia.org/wiki/Dustforce
- You are janitors; you sweep dust off surfaces and creatures. **Combo grows with every bit of dust cleaned** and
  breaks after "a few seconds" without cleaning, or when hit. A full combo bar unlocks a screen-clearing super.
- Two grades per level: **Completion** (all dust cleaned) and **Finesse** (combo never broken), each D…A, S.
  Only S/S earns a key.
- Frustrations: anything below S/S is a "hollow victory" with nothing to show for it; moving faster than the
  camera pans was a "major pain".
- Lesson: **"cleaning" (restoring) can carry the full feel of combat**; but all-or-nothing perfection gates
  frustrate.

### 4.5 Devil May Cry — the style rank
Sources: Shacknews [S] — https://shacknews.com/article/110322/stylish-points-and-style-ranks-in-devil-may-cry-5 ; other guides [snip] — https://blog.hyperx.com/article/7224/all-style-ranks-in-devil-may-cry-5
- Ranks D, C, B, A, S, SS, SSS; every hit adds points, harder/varied attacks more; ranged poking gives "next to no
  style"; repeating the same attack lowers the gain [snip]; **one hit taken drops 1–2 ranks**; meter decays when
  you stop attacking [snip].
- For us: the *rank letters and shouted words* are exactly the "cheering" our direction forbids. The useful part
  is the hidden rule: **variety is rewarded, repetition decays, pressure must be kept up.**

---

## 5. Rhythm-action hybrids: actions on the beat are stronger

### 5.1 Crypt of the NecroDancer — forgiveness learned the hard way
Source: Ryan Clark, *Game Design Deep Dive* [P] — https://gamedeveloper.com/audio/game-design-deep-dive-finding-the-beat-in-i-crypt-of-the-necrodancer-i-
- First window: **20 % of a beat** → at 120 BPM (500 ms per beat) you had to be within **100 ms**. A miss = the
  move failed, which in a fight meant death and frustration.
- Clark widened it until "it felt best at **100 percent**", added an **auto-calibration** (a leaky integrator that
  tracks whether the player is consistently early or late and shifts the effective beat, capped at **½ beat**).
- Observation: **players drift off-beat exactly when stressed**, so a strict window punishes the most exciting
  moments. Conclusion: "requiring accuracy is just frustrating"; challenge should come from tactics.
- Missing the beat resets the gold multiplier ("groove chain") [snip] — https://en.wikipedia.org/wiki/Crypt_of_the_NecroDancer

### 5.2 Hi-Fi Rush — the game makes you on-beat
Sources: Xbox Wire oral history [P] — https://news.xbox.com/en-us/2023/10/04/hi-fi-rush-exclusive-oral-history/ ;
Game Developer [P] — https://gamedeveloper.com/production/hi-fi-rush-devs-retrospective-rhythm-action-game ;
Unreal Engine interview [snip] — https://www.unrealengine.com/en-US/developer-interviews/hi-fi-rush-was-inspired-by-shaun-of-the-dead-and-futurama
- An early idea — missing the beat cancels the attack — was rejected: "No, that just feels terrible." The mantra:
  rhythmic, but "can never sacrifice responsiveness and player freedom"; "we support you whenever you press a button".
- Engine detail [snip]: whatever the input timing, the action is **interpolated so its hit lands on the beat**;
  animations with a lead-in are timed so their *finishing point* lands on the beat. No fail state; on-rhythm inputs
  are rewarded.
- Playable tempo range found by trial: **130–160 BPM**; tempo used as a difficulty knob. Battles start on measure
  boundaries. Every animation fits the beat; enemy attacks land on rhythm.
- Sound design "completely reversed": hit sounds and combo stingers were **made bespoke per music track**.
- Players who spam light attacks can finish but won't get a high rank: variety is rewarded, not forced.

### 5.3 Sayonara Wild Hearts — flow, not beats
Sources: Game Developer [P] — https://www.gamedeveloper.com/design/paring-down-the-elegant-control-scheme-of-i-sayonara-wild-hearts-i- ;
GamesBeat / Nintendo Everything [snip] — https://nintendoeverything.com/interview-sayonara-wild-hearts-dev-on-the-name-making-a-non-rhythm-music-game-more
- **One stick + one button** for movement, attacks, jumps; early prototype had a single contextual button with no
  prompts. Extra-input ideas (cannons, bow) were redesigned to fit. "**Never once a traditional tutorial**."
- Levels were built by timing parts of each song to jumps/presses; the studio wanted a game about "the **flow** of
  music instead of the beats".
- Lesson: **a tiny verb set, staged by the music, can carry a whole emotional arc.** Very close to our tone.

---

## 6. Tool-based traversal and non-violent action

### 6.1 Jusant — climbing as the whole action, no combat
Sources: Game Developer [P] — https://www.gamedeveloper.com/design/unlocking-the-catharsis-of-climbing-in-meditative-puzzler-jusant ;
Common Climber interview [snip] — https://www.commonclimber.com/jusant.html
- **Left trigger = left hand, right trigger = right hand**; release both → gravity; the stick searches for holds.
  Arms only (legs on bumpers were "too complicated").
- Tools: double jump, **deployable pitons** that bridge gaps, a rope for abseiling and "leaps of faith".
- **Stamina** for long ascents; part of it refills when you rest. Environment modulates it: in the sun biome,
  bright sun drains stamina → choose shaded routes. **Light changing the cost of action** — close to our world.
- All tools available from the start; challenge ramps by environment and wall design.
- Why non-violent: "having a violent game, or competitive game was not the mood at all" [snip].

### 6.2 Grapples and swings (engineering notes)
Sources: devlogs and guides [snip] — https://serfofcinder.itch.io/archetype-portal-to-hell/devlog/722682/the-making-of-the-grappling-hook ,
https://www.moddb.com/games/hake/news/hake-devlog-2 , https://coolasjake.github.io/projects/grappling-hooks.html
- Two archetypes: **pull-in** vs **swing-under**. Aiming: precise (Flinthook) vs **auto-aim** where only timing
  matters and difficulty lives in level design.
- Spring ropes bounce and bleed energy each discrete step; robust fix = **store the rope length and project the
  position back onto the circle every step** (a rigid constraint), re-raycast for wrap-around.
- Feel affordances matter more than physics: let the player drift sideways a little after release.
- In a deterministic 120 Hz core, a rigid-length pendulum with projection is exact and testable.

### 6.3 Sky: Children of the Light — the candle as social action
Sources: Wikipedia [S] — https://en.wikipedia.org/wiki/Sky:_Children_of_the_Light ; GameSpot review / others [snip] —
https://www.gamespot.com/reviews/sky-children-of-the-light-review-flying-free/1900-6417262/
- The player always holds a candle: it lights shrines and unlit lanterns, **lights other players' candles**, burns
  away dark vegetation, scares creatures in the dark [snip]. Collected winged light raises how far you can fly [S].
- Neighbour warning: "a candle-bearing figure lights other flames" is Sky's social image. Our flame-to-flame
  passing exists already (R2); keep our *staging* away from Sky's (caped child, flight, wings).

---

## 7. Feel: hitstop, shake, rumble

### 7.1 Hitstop (Sakurai)
Source: Sakurai's Famitsu column, translated by Source Gaming [S, translation of primary] — https://sourcegaming.info/2015/11/11/thoughts-on-hitstop-sakurais-famitsu-column-vol-490-1/ ;
Smash hitlag values [S] — https://www.ssbwiki.com/Hitlag
- Both parties freeze for the **same** duration; longer for stronger hits; per-move modifiers (projectiles less,
  electric more); a **cap** on the maximum.
- During the freeze the struck body **vibrates** — grounded side-to-side, airborne up-and-down (so feet never sink
  into the floor) — **starting large and shrinking** over the freeze; vibration amplitude scales with camera
  distance; hurtboxes do not move with the vibration.
- In crowds hitstop slows the game, so it is kept short there.
- Numbers: a 15 % hit gives **8 frames** in Melee, **15 frames** in Ultimate (= 16 / 30 steps at 120 Hz).
- For a traversal strike (no damage) the right range is short: suggestion **3–6 frames (6–12 steps, 50–100 ms)**.

### 7.2 Screenshake (Vlambeer)
Source: Game Developer summary of Jan Willem Nijman's talk [S] — https://gamedeveloper.com/design/vlambeer-co-founder-shares-advice-on-building-better-action-games
- A dull shooter becomes exciting through ~30 small tweaks. Two concrete: shake **opposite** to the player's shot
  (recoil, not noise); a 33 % chance of a harmless extra burst on enemy death (variety in feedback).
- Others from secondary summaries [snip]: bigger effects, **permanence** (smoke, marks that stay), slow-motion.
- For our adult/cinematic camera: shake must be *directional and tiny*; permanence fits perfectly (a lamp stays lit).

### 7.3 Rumble hardware and practice
- **Xbox/PC (GameInput)** [P] — https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/input/gameinput/structs/gameinputrumbleparams :
  four channels, each a normalised **0.0–1.0**: `lowFrequency`, `highFrequency`, `leftTrigger`, `rightTrigger`.
  Usable on controllers without all four motors. In XInput the **left = low-frequency** (heavy thud) motor, the
  **right = high-frequency** (buzz/ring) motor [snip] — https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/input/xinputongameinput/structs/xinput_vibration
- **DualSense (Astro's Playroom)** [P] — https://blog.playstation.com/?p=343436 : you *feel* different surfaces
  while rolling; climbing: weak holds need a lighter trigger pull or they break — "you can feel the tension as you
  clinch onto each rock"; thrust grows with trigger pressure; a spring suit's tension is set through trigger
  resistance.
- **Accessibility** [P] — https://gameaccessibilityguidelines.com/include-toggle-slider-for-any-haptics/ :
  a toggle *and* a slider; **separate sliders per haptic type**, like audio buses; haptics can cause pain (RSI,
  carpal tunnel) and sensory overload. Never carry game-critical information only in rumble.
- Practice [snip] — https://www.wayline.io/blog/responsible-controller-vibration : less overall, quality over
  quantity, rumble should complement the sound, each event its own pattern.

---

## 8. Games where lighting lamps, torches or beacons is itself the action

| Game | What lighting does | Source |
|---|---|---|
| **The Pathless** | lighting 3 obelisks per region opens its confrontation; spirits freed, land returns to colour | [S] https://wccftech.com/review/the-pathless-trail-worth-sticking-to/ |
| **Sky: Children of the Light** | candle lights shrines, lanterns, other players' candles; burns dark plants | [snip] https://www.gamespot.com/reviews/sky-children-of-the-light-review-flying-free/1900-6417262/ |
| **Candleman** | you *are* a candle; **10 s of light per level** in total, light other candles as you go; darkness otherwise | [snip] https://www.destructoid.com/review-candleman/ , https://techraptor.net/content/candleman-complete-journey-review |
| **Ori and the Blind Forest** | lanterns are Bash points (launch off them) | [S] https://kb.speeddemosarchive.com/Ori/Skills_and_Abilities |
| **Thief** | fire arrows ignite, water arrows extinguish; shadows are safety | [S] https://www.thegamer.com/best-games-light-lighting-gameplay-mechanic/ |
| **Darkest Dungeon** | torch dims each room; bright = safer, dim = more loot | [S] same |
| **Dark Souls 2** | limited torches light areas, make some enemies cower, water puts them out | [S] same |
| **Alan Wake** | flashlight burns darkness off enemies before they can be hurt | [S] same |
| **Zelda: A Link to the Past** | lighting torches reveals invisible walkways | [snip] https://www.avclub.com/9-great-videogame-flashlights |
| **Sea of Thieves** | a held lantern raised lights other lanterns | [snip] https://seaofthieves.wiki.gg/wiki/Lanterns |
| **Boktai** | real sunlight sensor charges the weapon | [S] thegamer |

Pattern: lighting is almost always either **a puzzle switch** (Zelda, Pathless obelisks) or **a scarce resource**
(Candleman, Darkest Dungeon, DS2). Almost nobody makes lighting *the rhythm of motion itself* — kindling at
speed, in a chain, without stopping. That gap is ours to fill (with care, §9).

---

## 9. Synthesis for Sunturn (scout's proposals, not decisions)

### 9.1 Ten rules the evidence supports
1. **Fudge everything in the player's favour** (Celeste): coyote 10 steps, jump buffer ~10–12 steps, halved gravity
   at apex while held, corner correction, generous strike hitboxes. All cheap, all deterministic.
2. **The pogo is straight down and only works on marked things** (Shovel Knight, Silksong's lesson). It cannot be
   cancelled mid-bounce; bounce height is fixed and learnable.
3. **Every move exits into the fast state** (Pizza Tower). No strike ends in a standstill animation.
4. **Hit to keep speed works only with dense targets**, and the puzzle spaces must use the same verb (Pathless).
5. **Combos are risk you can see and choose to bank** (THPS); break on a fall, never on a slightly late press.
6. **Two grades of one input: ordinary and perfect** (OlliOlli +1/+2, perfect = small speed boost). Never fail on
   ordinary.
7. **On-beat is a bonus, never a gate** (NecroDancer's retreat from 100 ms, Hi-Fi Rush's "that just feels terrible").
   Snap the *hit moment* to the beat if the input is within the window; auto-calibrate per player; tempo 130–160 BPM
   is where action rhythm feels good, our quieter chapters could sit lower.
8. **Variety rewarded, repetition decays** (DMC, THPS, OlliOlli) — but *without* letters or shouted words.
9. **Long chains need checkpoints** (Path of Pain criticism; Dustforce all-or-nothing "hollow victory").
10. **Feedback is layered: hitstop 6–12 steps + body vibration that shrinks + directional micro-shake + bespoke sound
    + per-material rumble**, every layer off-switchable, rumble on separate sliders.

### 9.2 What our rules and tone forbid (read before designing)
- `MECHANIC.md` R1.5: **nothing goes out by itself.** So no "your flame dies if you stop" timer like Candleman or a
  Pizza Tower countdown that kills the fire. A combo timer may exist only as a *rhythm/score* idea, never as the
  flame's life.
- R2: a held flame meeting a lit flame transfers an hour (younger gives). **Kindling at speed changes hours** — an
  action chain through lamps "of the place" would rewrite the puzzle state. Either action targets carry no puzzle
  role, or the chain is *the* puzzle and is authored to it. Open question for the designers.
- `DIRECTION_V2.md` §4.7: no celebratory sounds, no mascots; §2: no cheering, no winks. So **no style letters, no
  score pop-ups, no "SSS"**. Combos must be **diegetic**: the lit chain behind her, a sound that grows, a camera
  that breathes wider.
- Lale does not kill. The sources show many ways the *feel* of combat survives without killing: cleaning
  (Dustforce), freeing (Pathless), climbing (Jusant), redirecting (Bash), striking hazards as springs (Hollow Knight).

### 9.3 Candidate verbs that fit the world (for the designers to judge)
- **The lamplighter's pole (fener sırığı)** — grandfather's tool; already a flame in R1.1. Struck straight down on
  marked iron/brass things (lamp caps, bell crowns, shutter hooks, weathervanes, a shaduf's beam end) → a fixed
  pogo bounce. Each material rings with its own pitch → the strikes make music. *Original*: the pole is a real
  period tool; we are not copying a cane, a shovel or a nail. (Avoid Shovel-Knight/DuckTales silhouettes: the
  pole is long, held two-handed, Lale vaults and plants it rather than riding it.)
- **Pole vault / plant-and-swing** off a marked socket (Jusant-style tool traversal; rigid-constraint pendulum).
- **Pass-kindling** (if R2 allows it in action spaces): touching the held taper/pole to a lamp *in passing* kindles
  it without stopping; a chain of lamps lit without touching the ground = the combo; landing = banked (they stay
  lit, R1.5 permanence); a fall = the chain ends, nothing is undone. The chain is drawn by the light itself.
- **Beat of the place**: each chapter has its own pulse (tower clock tick, shaduf creak, incense bell, foghorn,
  orloj). A strike within the window lands on the pulse (Hi-Fi Rush snap) and rings brighter/bounces a little
  higher (OlliOlli "perfect"). Never fails off-beat.
- **What opposes her** (open): forces rather than creatures — wind, current, weight, dark, a swinging mechanism, the
  orloj's figures. Struck, redirected or ridden; never killed. The Pathless's "you cannot die; you are knocked out
  of the arena" is a good failure model for an adult, non-violent game.

### 9.4 Engineering notes for the 120 Hz deterministic core
- All timers in **integer steps**: coyote 10, buffer 12, hitstop 6–12, pogo invulnerability window, beat window
  derived from tempo (e.g. 140 BPM = 51.43 steps per beat — use fixed-point beat phase, not floats accumulating).
- **Hitstop** = core freezes simulation of the two bodies (or the whole world for a small strike) for N steps;
  the shell may *only* render the vibration (amplitude decays linearly to 0 over N steps; axis by grounded/airborne).
- **Beat snap**: core holds a beat phase φ∈[0,1); if a strike is pressed within ±w of a beat, schedule its contact
  at the beat step (Hi-Fi Rush) — bounded delay ≤ w so it never feels laggy; outside w it resolves immediately as
  "ordinary". Optional per-player calibration offset (NecroDancer, capped at ½ beat).
- **Rumble** is an output command like audio: `{low, high, left_trigger, right_trigger, attack_steps, hold_steps,
  release_steps}` in 0–1 (maps 1:1 onto GameInputRumbleParams); the shell plays it. Per-category gain (impact,
  ambience, flame) for the accessibility sliders. Tuning starting points (unsourced, to test): pogo on brass —
  high 0.7 / low 0.2 for 6 steps; on stone — low 0.6 / high 0.1 for 8 steps; kindling — low 0.25 swell over 60
  steps; landing a banked chain — low 0.4 for 12 steps.
- **Combo state** = list of events in the current airborne run (target ids, perfect flags); banked on ground
  contact; repetition of the same target id within a run adds nothing (THPS rule, cheap).

---

## 10. Neighbours: what each does, the lesson, what to stay clear of

| Game | What it does | Lesson | Stay clear of |
|---|---|---|---|
| DuckTales | pogo on cane anywhere | bounce as traversal is ancient and joyful | the cane-pogo silhouette |
| Shovel Knight | straight down-thrust, only on bounceable things, not cancellable | intentional pogo; strikables placed so hitting is always a choice | shovel; knight; 8-bit look |
| Hollow Knight | pogo off enemies/spikes/objects | hazards become springs | nail, bug world, saw gauntlets without checkpoints |
| Silksong | 45° dive bounce | an angle makes the pogo hard to read | diagonal pogo |
| Ori (Blind Forest) | Bash: launch off enemy/projectile/lantern, target thrown opposite | redirect strikes are the most loved verb of the genre | lantern-bash, aim-arrow freeze look |
| The Pathless | shoot talismans to refill run gauge and gain speed; light obelisks; free spirits; cannot die | hit-to-flow; non-lethal bosses | eye talismans, eagle, bow |
| Tony Hawk's Pro Skater | multiplier of chained tricks, manual links, bail loses all | visible unbanked risk | score pop-ups, trick names on screen |
| OlliOlli | perfect landing/grind = +2 and speed | two grades of one input | — |
| Pizza Tower | 6–7 s combo timer, no health, every move returns to dash | flow states | timer pressure on a flame (breaks R1.5) |
| Dustforce | combo from cleaning; S/S grades | restoration can feel like combat | all-or-nothing gating |
| Devil May Cry | style rank D–SSS | variety rewarded | letter ranks, shouted words |
| Crypt of the NecroDancer | move on beat; window widened, autocalibrated | never fail on timing | grid, dungeon |
| Hi-Fi Rush | inputs snapped to beat, no fail state, bespoke stingers | the game makes you on-beat | cartoon rock tone |
| Sayonara Wild Hearts | stick + one button, music-staged, no tutorial | tiny verb set, big arc | pop-album neon |
| Jusant | triggers = hands, pitons, rope, stamina modulated by sun | tool traversal without violence; light changes cost | the tower/vertical world |
| Sky | candle lights lanterns and other players | flame passing as connection | caped child, flight, wings |
| Candleman | 10 s of light per level | light as scarce resource | burning-down budget (contradicts R1.5) |
| Celeste | ten forgiveness rules, refill crystals | fudge in the player's favour | the dash-hair read |

## 11. Unsure / not verified
- Celeste coyote time 5 frames: fan wiki via search, not the developer.
- Ori: the time-freeze while aiming Bash is widely known but no fetched page states it.
- Pizza Tower combo length: 7 s (Wikipedia) vs 6 s (fandom); obstacle −2 vs −2.5 s; versions differ.
- THPS repeated-trick reduction rate and special-meter drain rate: not published in anything I could read.
- Hollow Knight pogo object list: wiki refused fetch; seen in a search summary only.
- Hi-Fi Rush beat interpolation detail: from the Unreal interview via search summary (page refused fetch); the
  "no fail, we support you whenever you press" stance is confirmed in the Xbox oral history.
- Rumble numbers in §9.4 are my starting points, not from any source.
