# Research: switching the state of the world at speed, and light as a mechanic

Scout report for the action layer of Gündöndü / Sunturn (2026-11-27). Topic: games in which the player flips
or carries a second state of the world while moving — two-world and two-era games, polarity and colour
switching, bubbles and zones of another rule, light that decides what exists or what is solid, shadow
platforming, day and night that change the level, carried fire. For each: the exact mechanic, how it reads in
motion, the best level idea built on it, what players complained about. Then: what is already taken, and where
the unclaimed ground lies for a game in which **many local hours, each owned by a flame, coexist on one screen
and are copied from flame to flame**.

Companion scouts: `research_strike.md` (pogo, chains, lamps-as-action, Sky, Candleman, Alan Wake) and
`research_feel.md` (Celeste-style forgiveness, numbers). This report does not repeat them. The mechanic
contest's originality scan (`../contest/scout.json`) already covers Skyward Sword's Timeshift Stones, Ary and
the Secret of Seasons, Braid World 6, Unbound, Planet Alpha and Momo; they are cited here only where new facts
were found.

**Evidence grades** (as in the companion reports):
- **[P]** read on a primary page: developer interview, developer article, official page.
- **[S]** read on a secondary page I fetched: wiki, review, critic article.
- **[snip]** seen only in a search-result summary; the page refused automated fetching (403/402/503) or its body
  did not load. Treat as likely, not certain.

Frame numbers are converted to our core's 120 steps per second where they appear. Sections 1–6 report what the
sources say. Sections 7–9 are the scout's synthesis for *our* game, marked as proposals, not decisions.

---

## 0. The answer in one screen

1. **Every famous "flip the world" game flips the WHOLE world, for everybody, at once** (Titanfall 2, Dishonored 2,
   Giana Sisters, Soul Reaver, The Messenger, Ikaruga, Outland, Hue, Mario's ON/OFF and Flip-Swap panels,
   Celeste's Core). That ground is taken, thoroughly.
2. **Every famous "zone of another rule" game has one or two kinds of zone, centred on the player or on fixed
   generators** (Unbound's portal around the player; Metroid Prime 2's safe-zone domes around crystals;
   Skyward Sword's timeshift spheres; Ary's season spheres). Also taken.
3. **Every famous "light decides what exists" game is binary** — lit/unlit (Closure, Lightmatter, Ori's
   Mouldwood Depths, Contrast, Schim). Also taken.
4. **Carried fire exists, as a timer or a key** (Zelda's Deku Stick from torch to torch; Candle's hand-flame from
   altars; Sky's candle; Candleman's 10 s budget). Carrying fire *as such* is not ours.
5. **What I found nowhere** (my searches cannot rule out small jam games): many simultaneous *values* of one
   continuous quantity (hour of day, 24 values, 7 visible bands) living side by side on one screen; each value
   *owned by a persistent flame*; values copied by contact under a precedence rule (the younger flame gives);
   and the *world's routines* — not its geometry — changing with the value. An extended search for exactly
   "each lantern carries its own time of day, several times of day on one screen" returned no game (§6.4).
6. **The single most transferable lesson for action**: the best switch games make the switch *a verb inside the
   movement* (Titanfall: mid-wallrun; Galaxy 2: the spin attack flips the panels; Mario Maker: a strike from
   below flips the blocks; Celeste: you dash *into* the switch) and pay for it with **perfectly aligned
   alternates**, **instant or near-instant change (≤ 0.7 s)**, and **a second channel besides colour** (shape,
   music, sound).
7. **The single most transferable warning**: players punish a switch that kills them unfairly (Hue's testers:
   "not my fault"; Unbound's portals opened inside danger; Titanfall testers warped out of bounds; Dying Light's
   night so harsh players skipped half the game).

---

## 1. Two worlds or two eras, flipped while moving

### 1.1 Titanfall 2 — "Effect and Cause" (Respawn, 2016)
- **Mechanic.** A wrist device swaps the player between the ruined present and the working past of one
  facility, instantly, at will, mid-run and mid-wallrun. Past: IMC soldiers; present: broken robots and
  wildlife. [S] https://en.wikipedia.org/wiki/Effect_and_Cause
- **How it is built.** Two complete maps stacked and aligned; the switch is a teleport by a fixed offset.
  Designer Jake Keating: *"what I'm essentially doing is making sure that those two levels line up perfectly"*;
  each switch *"I just teleport you the exact distance to the other level"*; *"It's actually a lot simpler than a
  lot of people have theorized online."* [P] https://www.vice.com/en/article/a-behind-the-scenes-look-at-the-best-mission-in-titanfall-2
  Any misalignment breaks the mechanic. [S] Wikipedia above.
- **Readability in motion.** A **blue flash marks where enemies are in the other time** — online "really early,
  even back to that original [prototype]" (Keating). [P] Vice above. The two eras differ in *everything*
  (clean vs. overgrown, lit vs. dark), so one glance after the swap tells you where you are.
- **Best level idea.** Wallrun on a wall that exists in one era, swap mid-run to cross a gap that only the other
  era bridges; swap away from a firefight to heal and re-enter behind the enemy.
- **A crucial tuning change.** An early version let enemies keep moving in the era you had left; it was changed
  (they wait) "to make the level more entertaining". [S] Wikipedia above. Lesson: *the world you are not in should
  not punish you for not watching it.*
- **Complaints / costs.** "the most labor and time-intensive level in the game", two major revisions; focus
  testers got stuck at dead ends and Keating resisted adding handholding; testers warped out of bounds.
  [S] Wikipedia; [P] Vice. Critics' main regret: too short — "wished he had more time with the mechanic"
  (Patrick Klepek). [S] Wikipedia.

### 1.2 Dishonored 2 — "A Crack in the Slab" (Arkane, 2016)
- **Mechanic.** The Outsider's timepiece: hold it up to **look at the other year (1849 vs 1852) through its
  crystal while you stay in your own**, then jump between the two. [S] https://kotaku.com/what-made-dishonored-2s-time-travel-level-so-good-1819596566
  Designer Thomas Boucher: BioShock 2 had a past/present level; *"we wanted to push that idea a bit more, use it as
  a gameplay tool this time"*; *"what can we offer players with this mechanic that other games have never tried
  to?"* [P via press] https://www.gamereactor.eu/the-time-hopping-level-in-dishonored-2-took-inspiration-from-one-great-bioshock-2-moment-1428993/
- **Readability.** The **peek** is the whole trick: you scout the other time before committing. The mansion is
  pristine in 1849 and ruined in 1852; Corvo's blink is disabled so the timepiece is the only tool. [S] Kotaku.
- **Best level ideas.** Lure a guard in 1849, watch where he walks in 1852, return and take him where he cannot
  see you; knock over a bust in 1849 so the 1852 corridor is clear; a 1849 locked door is passable in 1852 through a
  broken grate. Causality: your past actions change the future, up to the owner's fate. [S] Kotaku.
- **Complaints.** Mainly about the surrounding morality/grading system, not the timepiece. [S] Kotaku.

### 1.3 Giana Sisters: Twisted Dreams (Black Forest Games, 2012)
- **Mechanic.** One button swaps dream and nightmare *while moving*; layout, enemies, music and the heroine's
  move-set all change (cute form: twirl / float; punk form: fireball dash that breaks enemies and blocks).
  [S] https://gameinformer.com/games/giana_sisters_twisted_dreams/b/xbox360/archive/2013/04/03/switching-between-innovation-and-frustration.aspx
- **Readability — the developers' rules.** [P] https://hardcoregamer.com/features/interviews/giana-sisters-developers-on-visual-challenges-upcoming-psnwii-u-releases/37010/
  - **Shape language, not colour:** light-world objects are *round and inflated*, dark-world objects *spiky and
    dried out* — "to create a breathing world when switching", with an added **wobble** during the morph.
  - **Speed:** "we had to let them morph relatively quickly in order to not slow down the game flow too much"
    (no figure given).
  - **Lighting fixes readability:** lighting, local fog and particles fixed "most" readability problems;
    **backlighting helped more than front lighting**; harmful non-animated things got particles (green poison
    on spiky plants), invisible platforms got distortion.
  - **Cost:** every asset made twice; morph pairs need the same vertex count and order; 3D asset production
    took **about three times longer**; the editor got one-click world switching.
- **Complaints.** One-hit deaths with imprecise jumps; a couple of far-apart checkpoints; no map; the reviewer
  stayed in the brighter world unless forced. [S] Game Informer above.

### 1.4 Legacy of Kain: Soul Reaver (Crystal Dynamics, 1999)
- **Mechanic.** Plane shifting between the material and spectral realms; the spectral realm is a warped version
  of the same place (fissures become passages, beams twist into paths) and is tied to the health system.
- **How it is built.** Amy Hennig: two data sets blended in real time; on the 3ds Max timeline, frame 0 = one
  realm and frame 1 = the other, **vertex positions and per-vertex light colours animated between them**;
  texture morphing was cut for memory and time. Look: 1920s German Expressionist cinema. [P] https://blog.playstation.com/2012/10/12/behind-the-classics-amy-hennig-talks-soul-reaver-secrets/
- **Lesson for us.** A world-state change can be *a continuous blend of one mesh and its light*, not a swap of
  two meshes — exactly what our bindings already do (`R6.6`, 0.6 s smoothing). Later games in the series
  reportedly ran two separately modelled levels and switched which one was visible [snip]
  https://gamespot.com/articles/legacy-of-kain-defiance-designer-diary-2/1100-6077965/ ("the spectral realm
  essentially doubles the amount of level content").

### 1.5 The Messenger (Sabotage, 2018)
- **Mechanic.** Moving through rifts sends the ninja 500 years forward or back; the presentation flips from
  8-bit to 16-bit. You do not toggle at will — you cross the rift areas. [snip]
  https://gamesbeat.com/?p=151121 , https://retro.nintendolife.com/news/2018/08/feature_how_the_messenger_aims_to_fuse_ninja_gaiden_metroid_and_castlevania_on_switch (503 on fetch)
- **Readability through sound.** Every stage track exists twice, **programmed from scratch twice in two
  different trackers** (FamiTracker for 8-bit, DefleMask for 16-bit); music *and* sound effects change with the
  picture. [snip] same sources. The team called the 8/16-bit system "one of the biggest challenges we had to
  tackle from a technical standpoint". [snip]
- **Lesson.** A second era is announced first by the *ear*. Our design already has this channel: the hour voice
  (`R7.1`, MECHANIC §4 layer 4).

### 1.6 Ratchet & Clank: Rift Apart (Insomniac, 2021)
- **Mechanic.** On some planets, **striking a crystal** swaps the whole planet to its alternate dimension; rift
  tethers pull the player through pocket rifts in motion.
- **How it reads.** A brief **white flash** covers the screen and the alternate loads under it; full transitions
  take **about 0.7 s**: Mike Fitzgerald, *"We transition you into it and then unload the old one and load the new
  one. It's all happening in that .7 seconds you're in there."*; pocket rifts teleport the character "thousands of
  miles away in an instant"; *"We use it in the game in some carefully structured way for gameplay reasons."*
  [P] https://digitaltrends.com/gaming/ratchet-and-clank-rift-apart-interview
- **Lesson.** A strike that flips the world is a satisfying action verb (the hit *is* the switch). 0.7 s is the
  upper bound a AAA team accepted for a full-world change; a local change can and should be faster.

---

## 2. Polarity, colour and toggles

### 2.1 Ikaruga (Treasure, 2001)
- **Mechanic.** One button flips the ship black ↔ white at any time. Same-colour bullets are **absorbed**;
  opposite-colour bullets kill. Every **10 absorbed bullets** store one homing-laser level, up to **12**; a
  homing laser is **10×** a normal shot. Your shots do **2×** damage to the opposite colour. Killing a same-colour
  enemy releases energy you can absorb — switch too early and it kills you. **Chain:** three kills of one colour
  in a row = a chain, worth 100 points, doubling each chain to a cap of **25,600**; one kill out of order resets
  it. [S] https://en.wikipedia.org/wiki/Ikaruga
- **Designer intent.** Colours cut from three to two to centre the game on "color-affinity"; an early version
  refilled ammo by absorbing (it caused firing pauses) and another lowered weapon power when absorbing — both
  dropped; CEO Masato Maegawa: testers find it hard *"not because it requires amazing reflexes… because of the
  polarity system, which means you have to use your head"* — "the real-time puzzle experience that is Ikaruga".
  [P] https://shmuplations.com/ikaruga/
- **Lesson.** The state you carry is both shield and weapon, and the **combo is defined by state** (three of
  the same colour). This is the cleanest prior art for "combos made of world-state". Its risk is equally clear:
  the most common player feedback was "this isn't an arcade game" — the puzzle layer can drown the thrill. [P] same.

### 2.2 Outland (Housemarque, 2011)
- **Mechanic.** Ikaruga's polarity in a 2D platformer: blue Light / red Dark; pass through barriers of your
  colour, hit enemies of the opposite colour, some platforms move only in the right polarity, later bosses and
  enemies change polarity on a timer so you must keep switching. [S] https://en.wikipedia.org/wiki/Outland_(video_game) ;
  developers' own pitch, "a cross between Ikaruga and Out of this World" [snip] https://blog.playstation.com/?p=52085
- **Complaints.** Difficulty; some later abilities "don't quite gel" with the light/dark motif; a late boss
  abandons the mechanic. [snip] https://www.gamesradar.com/outland-review
- **Stay clear of.** Two-colour polarity in a side-scroller, absorbing projectiles of your colour.

### 2.3 Hue (Fiddlesticks, 2016)
- **Mechanic.** Change the background colour; any object of that colour vanishes (stops being solid). Colour
  wheel on the right stick; up to eight colours. [S] https://www.thesixthaxis.com/2016/08/12/hues-shifting-colours-hide-a-delightful-puzzle-platformer/
- **Readability and fairness, from the developer** (Henry Hoffman): a **dot indicator** on the wheel because
  players picked the wrong colour; the **overlap allowance grows with falling speed** and shrinks when running;
  difficult puzzles are followed by downtime; testers thought the game "was unfair, that they were losing and it
  wasn't their fault" — fixed with more forgiving timing. [P] https://www.vice.com/en/article/the-making-of-indie-puzzle-game-hue-part-ii
- **Time slows while the wheel is open**, so you can switch mid-jump; it feels best switching "right at the last
  second"; colour-blind mode puts symbols on colours (pattern overlays were tried and made it noisier and harder).
  [S] Sixth Axis above.
- **Lesson.** If the world changes under a moving body, **forgiveness has to scale with speed**. And *a selector
  slows time* is a well-known device — we have one already (raising the astrolabe stops nothing; see §8.3).

### 2.4 Mario: the ON/OFF Switch and the Flip-Swap panels (Nintendo)
- **ON/OFF Switch** (Super Mario World 1990 → Mario Maker 2 → Wonder): hit from below, by a cape, or by a thrown
  shell; red and blue blocks swap which is solid, track junctions and conveyors reverse; in *Wonder* it also
  changes **light radius**. ON/OFF text flashes. [S] https://www.mariowiki.com/ON/OFF_Switch
  In the maker, the inactive set is drawn as an outline. [snip] https://attackofthefanboy.com/?p=726677
- **Flip-Swap panels:** Galaxy 2 — red/blue panels flip **every time Mario spins** (his attack); 3D Land/3D
  World/Bowser's Fury — they flip **on every jump**, and "the player can rarely fully abstain from jumping".
  [S] https://www.mariowiki.com/Flip-Swap_Platform
- **Lesson.** The purest "action verb = world flip": the attack or the jump *is* the toggle, so a combo of
  moves is a sequence of world states. Taken, and Nintendo-signature: do not tie a global toggle to jump or
  attack.

### 2.5 Celeste — Chapter 8, the Core (Maddy Makes Games, 2018)
- **Mechanic.** Dash into a hot/cold switch and the whole room inverts: rising magma becomes rising ice, hot
  bumpers become cold ones, fire balls and launching blocks become their ice counterparts; dash refills are
  restricted in the chapter. [snip] https://celestegame.fandom.com/wiki/Hot_and_Cold ,
  https://celestegame.fandom.com/wiki/Into_the_Core (402 on fetch)
- **Lesson.** A global toggle hit *in mid-route* ("bounce on the newly transformed bumper") makes a flip part of
  the flow. Taken; and it is a two-state flip again.

---

## 3. Bubbles and zones of another rule

### 3.1 Unbound: Worlds Apart (Alien Pixel, 2021)
- **Mechanic.** A circular portal opened around the player reveals another dimension inside it: platforms that
  exist only there, other physics, other monster behaviour; **ten portal types** (one follows the player, one
  works as a flashlight only while you stand still). [snip] https://www.godisageek.com/2020/04/unbound-worlds-apart-shows-promise-with-its-prologue ,
  https://worthplaying.com/article/2020/8/11/previews/121071 , https://store.epicgames.com/p/unbound-worlds-apart?lang=ms
- **Costs.** Portals anywhere meant two complete worlds, and the team had to stop players dying because they
  opened a portal in a dangerous spot. [snip] https://www.pcgamesn.com/unbound-worlds-apart/making-it-in-unreal-unbound-worlds-apart (404 on fetch)
- **Stay clear of.** A bubble of another world centred on the player; a "flashlight portal".

### 3.2 Metroid Prime 2: Echoes — Safe Zones (Retro, 2004)
- **Mechanic.** Dark Aether's air hurts; **Light Crystals and Light Beacons emit Safe Zones** — usually spheres
  that meet the floor as domes, sometimes cylinders — where Samus takes no atmosphere damage and slowly regains
  energy. Shooting a crystal with the **Light Beam energizes** it (it then damages dark creatures that touch it);
  dark energy **nullifies** it for a while; light + dark **super-charges** it into a field that draws dark
  enemies. Bosses switch them off. [S] https://metroidwiki.org/wiki/Safe_Zone
- **Lesson.** The direct ancestor of "a zone of light where another rule applies, re-powered by shooting it".
  It is exactly the **light = safety, dark = harm** frame our tone wants to avoid (§8.5).

### 3.3 Already covered by the contest scout (not repeated)
Skyward Sword (Timeshift Stones, carried orb, the boat that carries a circle of the past), Ary and the Secret
of Seasons (season spheres), Braid World 6 (slow-time ring), Planet Alpha (turn the day, world reacts). See
`../contest/scout.json` and `../MECHANIC.md` §9.

---

## 4. Light that decides what exists, and shadow platforming

### 4.1 Closure (Eyebrow Interactive, 2009 Flash / 2012)
- **Mechanic.** Only lit things exist: platforms and walls are solid only in light; walk through unlit walls or
  fall through unlit floors; light comes from bulbs, hinged spotlights and **carried orbs**; orb pedestals, keys,
  vines tied to orbs. [S] https://en.wikipedia.org/wiki/Closure_(video_game)
- **Designer's framing** (Tyler Glaiel): *"that which is illuminated exists, and that which isn't, doesn't"*;
  "in some situations, you need the light, and in others it just gets in the way"; deliberately away from
  "Dark = Bad, Light = Good"; the remake replaced "guesswork" puzzles with "thinking" puzzles, adding physics,
  water and spotlights. [P] https://gamedeveloper.com/game-platforms/road-to-the-igf-i-closure-i-s-tyler-glaiel-and-jon-schubbe
- **Stay clear of.** Light toggling solidity; carried light orbs that make floor.

### 4.2 Lightmatter (Tunnel Vision, 2020)
- **Mechanic.** First-person: shadows on floors kill; place and move lights to make a path.
- **Readability.** Thresholded diffuse (flat toon light) + gradient; **edge lines whose colour inverts in dark
  pixels — "made the darkness visible"**; tar-like distorted reflections only on dark, upward-facing floor.
  **Death is slowed on purpose:** the player *sinks*, which "gives the players time to understand what is
  happening instead of killing them instantly"; the first version was "as quick as possible" and was lengthened
  (exponential slow-down, screen distortion, FOV vertigo, bubbles). [P] https://gamedeveloper.com/design/programming-visual-effects-for-lightmatter
- **Complaints.** Timing sections over rotating fan shadows and moving platforms got tedious; late puzzles feel
  "conspicuous in their design". [snip] https://www.slantmagazine.com/games/lightmatter-review/
- **Lesson.** When a light state can hurt, *show the transition slowly and readably*; never instant-kill on a
  light boundary.

### 4.3 Ori and the Will of the Wisps — Mouldwood Depths (Moon Studios, 2020)
- **Mechanic.** A dark region: stay out of light more than a few moments and you die; carried light from
  glowing bugs and the Flash ability (which also damages enemies) keep you safe; freeing the area's wisp lights
  it permanently. [snip] https://tvtropes.org/pmwiki/pmwiki.php/VideoGame/OriAndTheWIllOfTheWisps
- **Developers.** Composer Gareth Coker: *"the first time we experimented with lack of light in the gameplay"* —
  50 string players on the stalker theme. Lead artist Jeremy Gritton checked readability with a **greyscale
  monitor**: *"Color can sometimes fool you into believing there is more value separation than there really is."*
  [P] https://www.inverse.com/gaming/ori-will-of-the-wisps-interview
- **Lesson.** The greyscale check is directly usable for our bands (MECHANIC §4 layer 1 already requires
  silhouettes by day). Light-as-life-meter with a chasing monster is a horror register we do not want.

### 4.4 Contrast (Compulsion, 2013)
- **Mechanic.** Dawn shifts into wall shadows and platforms on the 2D shadows of real 3D objects and lights;
  some areas let you move a light and so rebuild the shadow landscape; a dash pulls you out of shadow briefly and
  back in. Guillaume Provost: *"all of the shadows in the game come from real objects in the scene"*, puzzles
  cannot be designed on paper; "how to visually communicate that interaction without compromising the mood";
  wall details had to be ignorable or "actual geometry they could stand on". [P] https://www.gameinformer.com/games/contrast/b/pc/archive/2013/04/04/diving-in-and-out-of-shadows.aspx
- **Complaints.** "when it works, it's incredibly satisfying, but the execution is simply terrible throughout
  much of the game". [snip] https://gamesbeat.com/contrast-review/

### 4.5 SCHiM (Ewoud van der Werf, Nils Slijkerman, 2024)
- **Mechanic.** You are a shadow-creature that can only move by jumping from shadow to shadow (cars, people,
  trees); shadows come from directional sun light by day and point lights at night/indoors; "some levels are set in
  the same place but at a different time of day". Animation matters because "it directly influences the shadows".
  Review lenses: "Moving around should always be fun", "The player should have eureka moments", "Every moment
  in-game should be screenshot-worthy". [P] https://www.gamedeveloper.com/art/considering-light-and-shadow-in-spirited-platformer-schim
- Early versions were harder platforming; the team chose a calmer game; four colours per level (the developer
  is colour-blind). [P] https://80.lv/articles/schim-creating-a-game-with-shadow-mechanics ; [snip]
  https://www.trueachievements.com/n50930/schim-interview
- **Lesson.** Moving shadows of everyday life (a passing car) as traversal is lovely and *taken*. Our nearest
  echo — routines change with hour — must not become "jump on the shadow".

### 4.6 Shady Part of Me (Douze Dixièmes, 2020)
- A girl in 3D and her shadow in 2D, controlled separately; light behaviour drives puzzles, but "reality was not
  always intuitive and could make puzzles almost impossible", so physics was bent; a very slow difficulty curve;
  **rewind** to undo mistakes, justified by the story. [P] https://www.gamedeveloper.com/game-platforms/playing-with-light-and-dark-in-the-ambitious-debut-i-shady-part-of-me-i-

---

## 5. Day and night that change the level

### 5.1 Dying Light (Techland, 2015) and its sequels
- **Mechanic.** Global cycle; slow zombies by day, aggressive ones and night-only Volatiles at night.
- **Designer.** Tymon Smektała: they wanted "two significantly different experiences that almost feel like two
  games in one" — "But they went too far with the night in the first game"; in Dying Light 2 many players were
  skipping the night entirely ("They basically weren't playing the night part of the game at all"); The Beast
  brings back a "night as hell". [snip] https://bloody-disgusting.com/video-games/3692724/interview-tymon-smektala-lead-designer-dying-light-2-overcoming-monsters-horrors-night/ ,
  https://pcgamer.com/uk/how-dying-light-2s-daynight-system-completely-transforms-the-city (both refused fetching)
- **Lesson.** If one state is punishing, players route around it and half the content dies. Every hour of ours
  must be *interesting to stand in*, never only a hazard.

### 5.2 Majora's Mask, Planet Alpha
Schedules by hour and "turn the day" are in the contest scout. Not repeated.

---

## 6. Carried fire

### 6.1 Zelda — the Deku Stick (Ocarina of Time, 1998, and after)
- Light a stick at a lit torch, carry it to unlit torches before it burns away; **gold "master torches" burn
  forever** and relight sticks; putting the stick away or swinging the sword stops the burn; some chains of torches
  go out again after a short time. No burn time found. [snip] https://zeldawiki.wiki/wiki/Deku_Stick (403),
  https://strategywiki.org/wiki/The_Legend_of_Zelda:_Ocarina_of_Time/Dodongo%27s_Cavern
- **Taken:** "carry fire from a permanent flame to a cold one". Our fixed flames (Grandpa's lantern) sit near this
  pattern; what differs is that our fire carries an *hour*, and nothing burns out (R1.5).

### 6.2 Candle: The Power of the Flame (Teku Studios, 2016)
- The hero's left hand is a candle: not eternal; relight at fire sources, light **altars** that become refuel
  points; snuff it to hide from guards, from bees, in rain and while swimming; a flash of flame reveals secrets.
  [S] https://hardcoregamer.com/reviews/review-candle/237067/
- **Complaints.** Sluggish, "unpredictable" controls; irritating backtracking; tiny visual cues; a narrator who
  repeats what the picture shows. [S] https://www.nintendolife.com/reviews/switch-eshop/candle_the_power_of_the_flame
- **Lesson for an adult, wordless game.** Do not narrate what the picture shows (our DIRECTION_V2 rule 2b.3 agrees).

### 6.3 Sky, Candleman, Alan Wake — see `research_strike.md` §6.3 and §8.

### 6.4 The search for our exact ground
An extended web search for a platformer in which "each lantern carries its own time of day" and "multiple times
of day coexist on one screen" returned no such game; the nearest hits are engine notes where point lights stay
independent of a global clock, a town toy where window groups light on their own schedules, and small jam games
(MothME: light lanterns each night; a day/night switch puts platforms to sleep). [S]
https://daisymazing.itch.io/mothme , https://axiom-games.itch.io/night-and-day . Not proof of absence.

---

## 7. What makes a world-state switch read and feel good AT SPEED (cross-cutting)

| # | Technique | Evidence | Number |
|---|---|---|---|
| 1 | **Perfect alignment** of the two states: same footprint, same anchors, only the state differs | Titanfall's stacked maps; Soul Reaver's one mesh with two vertex frames | 0 cm misalignment tolerated |
| 2 | **Change fast**; hide any slow part under a flash | Rift Apart 0.7 s total under a white flash; Giana "morph relatively quickly"; Titanfall instant | ≤ 0.7 s whole world |
| 3 | **A second channel besides colour**: shape language | Giana round/inflated vs spiky/dried | — |
| 4 | **Sound announces the state** | The Messenger: every track twice, SFX too; Giana's music changes | 2 full scores |
| 5 | **Show the other state before committing** | Dishonored 2 peek; Mario Maker outlines of inactive blocks; Titanfall blue enemy flash | — |
| 6 | **Forgiveness scales with speed** at a state boundary | Hue: overlap allowance larger while falling, smaller while running | — |
| 7 | **Selector slows time** | Hue's wheel | — |
| 8 | **Never kill instantly on a state edge**; let the player understand | Lightmatter's sinking death; Unbound's anti-unfair-portal work; Titanfall out-of-bounds bugs | — |
| 9 | **The state you leave waits** | Titanfall: enemies in the other era no longer act | — |
| 10 | **Combo defined by state** | Ikaruga: 3 same-colour kills = chain, ×2 per chain to 25,600, reset by one off-colour kill | 3, ×2, cap |
| 11 | **Action verb = toggle** | Galaxy 2 spin; 3D World jump; ON/OFF hit from below or by thrown shell; Celeste dash into switch; Rift Apart strike a crystal | — |
| 12 | **Value check in greyscale** | Ori (Gritton) | — |
| 13 | **Backlight beats frontlight** for readability; particles mark harmful static objects | Giana devs | — |
| 14 | **No state may be merely punishing** | Dying Light 2 night skipped | — |
| 15 | **Budget honestly** | Giana ×3 asset time; Soul Reaver "doubles level content"; Titanfall most expensive level | ×2–×3 |

---

## 8. Already taken — stay clear

Do not build, show or market:
1. **A global two-state toggle** of the whole screen on a button, a jump, a spin or a strike (Giana, Titanfall,
   Soul Reaver, Outland, Ikaruga, Hue, Galaxy/3D World panels, ON/OFF, Celeste Core, Rift Apart crystals).
   Our sky-turning is global but continuous over 24 hours and already established in our design; never reduce it
   to day/night on a button.
2. **Two colours/polarities with absorption** of hazards of your colour (Ikaruga, Outland).
3. **A circle of another world around the player** or a "flashlight portal" (Unbound); **domes of safety** around
   crystals re-powered by shooting (Metroid Prime 2); spheres/orbs of past or season (Skyward Sword, Ary).
4. **Light makes floor** / only lit things exist (Closure); **shadow kills** (Lightmatter); **dark kills unless you
   carry light**, with a stalker (Ori's Mouldwood).
5. **Jumping between shadows** of passers-by (SCHiM); **walking in wall shadows** (Contrast); girl + shadow pair
   (Shady Part of Me).
6. **Peeking at the other time through a hand-held lens and jumping there** (Dishonored 2). Note: our lenses
   kindle, they never show; keep it so — *no lens may ever be looked through to preview an hour* (this also keeps
   MECHANIC's "no hint previews").
7. **A torch-to-torch fuse with a burning stick** (Zelda), **a hand-candle that must be refuelled at altars**
   (Candle), **a light budget that runs out** (Candleman).
8. **8-bit/16-bit era swapping** as presentation (The Messenger).
9. Words: "timeshift", "time bubble", "hour-lily" (MECHANIC §9), plus "polarity", "dimension shift", "rift".

---

## 9. The unclaimed ground — and how an action layer can stand on it (proposals)

Everything below is the scout's proposal, built to stay inside `MECHANIC.md` R1–R11 unless it says otherwise.

### 9.1 What is ours, stated as a design property
- **Many values, not two.** One screen can hold 18:47, 05:17, 12:00 and 20:00 at once (the Street of Four Hours).
  No game above has more than two simultaneous world states visible, except Unbound's portal types (one at a time).
- **States owned by persistent things in the world, not by the player.** A flame keeps its hour until put out.
  The player *edits the world's map of hours* by moving fire, rather than toggling herself.
- **Copy by contact with a precedence rule** ("the younger flame gives"). That is a small, readable graph
  operation; nothing above has it.
- **Routines, not geometry.** What changes is what people, animals, cloth, flowers and clocks *do* at that hour.
  Every taken game above changes solidity, damage or layout.

### 9.2 Turning that into second-by-second fun without copying (ideas for the contest designers)
1. **Routines as traversal ("the hour builds the street").** Each band brings its own *familiar, physical* set of
   things into or out of reach: noon → laundry lines strung and sheets out (springy to land on), awnings rolled
   down, shutters flat open (ledges); evening → stools and tables out, shutters half-closed, swallows roosting on
   wires; before-dawn → baker's boards out, carts parked; blue hour → gas-lamp arms swung out, boats at the pier.
   A run through a street of several lamps is a run through several hours, each offering a different handhold.
   This is *not* Closure (light does not make matter; it changes what the town is doing) and not Giana (no global
   flip). Requires: traversal props become `of_place`; see §9.4 for the engineering.
2. **The pass-kindle at speed is the combo.** From `research_strike.md` §9: touching the carried taper or the
   pole to a lamp in passing kindles it without stopping. Add the Ikaruga lesson: a **band streak** — lamps given
   the same band in one unbroken run (no landing, or within a short window) form a chain; a different band breaks
   it. The reward must be in the world, not a score (adult tone): e.g. a whole row of shutters opening in sequence,
   a street's hour voice swelling, a held note. *Conflict:* R2.2 means a lit lamp *gives* to an older taper; a
   pass-kindle must only ever touch *unlit* or *older* lamps, or the taper changes hour mid-chain. The designer must
   decide: either "only unlit lamps in action spaces", or the streak is *about* the hour changing in your hand
   (a relay where each lamp hands you its hour — the younger flame gives — and the next lamp gets it). The second
   is new and very ours: **the relay.**
3. **The relay (unclaimed, recommended for study).** My reading of R1.4 + R2.2 (to be confirmed by the
   designers): a flame that takes an hour has just been *kindled*, so it becomes the youngest flame in play. Then a
   pass-kindling run behaves like this — at each burning lamp, whichever of (taper, lamp) is younger gives; if the
   lamp gave, the taper is now the youngest and gives that hour to every later lamp in the run. So **the hour
   that floods a street is the hour of the youngest flame the run touched first**, and the player chooses it by
   where she enters the row and in what order she touches lamps (and by what she did to the taper before: a fresh
   kindling at Lokum makes the taper youngest of all). A row of lamps at four hours, run left-to-right or
   right-to-left, ends at a different single hour. The rule is already signed (R2.2); the action layer only needs
   reach-in-passing and a touch window. It is a combo whose *grammar* is the game's rule. Risk: it collapses many
   hours into one — the opposite of the Street of Four Hours — so it belongs in its own spaces, and IX2 must stay
   protected (no pass-kindling there unless the designer wants it).
4. **Strike to share, never to toggle.** Rift Apart and Mario tie a strike to a *global* flip; ours should tie the
   pole's strike to *one* flame's contact (lamp caps, bell crowns), so the hit is a local event with a local
   consequence. That keeps us out of §8.1.
5. **Lokum's pool as a moving island at walking pace.** Unbound's following portal is player-centred and
   instant; Lokum's is slow (≈ 0.6 m/s), small while walking (1.2 m), and *his*. An action set piece can be built
   on outpacing and waiting for him: Lale clears a route ahead at speed; the route only "comes to life" when the
   slow pool arrives. Rhythm of sprint and wait — calm in a game with action, which fits the tone.
6. **Opposition without killing, without "dark = bad".** Closure's warning and our tone both reject light-vs-dark
   monsters (Metroid Prime 2, Ori). If anything opposes Lale, let it be *time behaving*: crowds that follow their
   hour (a market emptying at its closing hour blocks or clears a lane), animals with schedules (a flock that rises
   at dawn), weather that belongs to the sky (wind is the sky's, R6.1). A thing that pushes against her is a
   routine, never a creature to beat. (R1.5 says nothing goes out by itself, so "the wind blows your taper out" is
   *not* available without changing the rule.)
7. **Sound and touch as the second channel.** Giana needed shape, the Messenger needed music. We have the hour
   voice already. Proposal (unsourced here; rumble data is in `research_feel.md`): each band gets a distinct
   *rumble texture* when Lale's body enters a non-quiet pool — e.g. a slow swell for night, a fine buzz for noon —
   so running through four pools is felt as four hours. Keep it very low; adult, not arcade.

### 9.3 Readability rules to adopt (from §7, mapped onto our cue stack)
- Same kit in and out of the pool is our version of **perfect alignment** (Titanfall, Soul Reaver) — already
  MECHANIC §4(a). Extend to traversal props: every hour-dependent ledge exists as the *same object* in both states
  (a shutter closed or open), never two meshes.
- Our 7 bands + glass + motes + hour voice are a stronger channel set than any game above; add **shape** where
  traversal depends on the hour (Giana): open/flat vs closed/upright silhouettes, readable in greyscale (Ori).
- **Telegraph before a traversal surface changes** (Mario Maker outlines; Dishonored peek). Proposal: a prop that
  is about to become usable shows its anticipation pose (a shutter unlatching, laundry being pegged) for a short
  beat before it is solid.
- **Never pull a surface from under her** (Hue, Unbound, Lightmatter). Proposal: a surface that would stop being
  available while Lale stands on or hangs from it waits until she leaves; the change then plays.
- **The pool you left waits** (Titanfall): already true — pools only change by the player's acts (R1.2, R1.5).

### 9.4 Engineering notes for the core (120 steps/s; for the engineer tonight)
- **Evaluation cost.** R5 resolves each `of_place` anchor against every lit flame in its room: O(anchors ×
  flames). With ~100 traversal props and ≤ 10 flames per room this is ~1,000 distance tests per step — trivial at
  120 Hz. Cache per-room lists; skip resolution for anchors whose nearest flames and Lokum did not move.
- **Latency budget for action.** The puzzle layer uses dwell 0.5 s for actors (R6.5), 0.6 s smoothing (R6.6),
  0.8 s pool growth (R3.2). That is right for puzzles and **too slow for traversal**: a ledge that appears 1.1 s
  after a pass-kindle breaks flow. Proposal: a separate class `traversal` with its own timings — state resolves on
  the step it changes, the *animation* plays a short anticipation (pick a value with the feel lab; the sources give
  0.7 s as a whole-world ceiling, so a single prop should be well below it), and solidity flips at the end of the
  anticipation. Determinism is unaffected: everything is step-counted.
- **Solidity must never change inside her collision box** (§9.3): the core holds a pending state per prop and
  applies it on the first step her box no longer touches the prop. Testable natively.
- **Hysteresis.** Keep R3.5 (+0.3 m) for traversal props too, so a running Lale at a pool's edge does not
  flicker a ledge in and out.
- **Progress stays latched (R6.8).** Traversal props must never feed a trigger; a validator rule like V10 should
  forbid it, so action-layer state cannot softlock a puzzle (K7).
- **Feedback events.** Every state change of a traversal prop emits one feedback event (sound + optional rumble
  texture by band) on the channel DIRECTOR_NOTES §5 already plans.

### 9.5 Where we are close to a neighbour and must be careful
| Our element | Neighbour | Keep it ours by |
|---|---|---|
| A pool where another hour applies | Unbound portal, Prime 2 safe zone, Skyward Sword stone | no edge, no dome, no ring (MECHANIC §4); owned by a flame, not by the player or a crystal; changes routines, not physics or damage |
| Carrying fire from a fixed flame | Zelda's Deku stick and master torches | no burn timer; the fire carries an *hour*; contact copies with a precedence rule |
| Kindling with a lens | Dishonored 2 timepiece | lenses never show, only kindle Lokum |
| Lamps lit in a chain at speed | Sky, Candleman (see `research_strike.md`) | the chain *is* the hour rule (the relay); no light budget; no social candle image in marketing |
| Hour-dependent traversal | Giana / Titanfall two-world platforming | many hours at once, local, persistent; routines of a town as the handholds; never a global flip |
| A strike that changes the world | Rift Apart crystal, ON/OFF switch, Galaxy spin | a strike touches one flame; consequences are local |

---

## 10. Sources (all fetched or seen; grade per §0 conventions)

Primary [P]:
1. Vice — Jake Keating on Effect and Cause: https://www.vice.com/en/article/a-behind-the-scenes-look-at-the-best-mission-in-titanfall-2
2. Gamereactor — Thomas Boucher (Dishonored 2): https://www.gamereactor.eu/the-time-hopping-level-in-dishonored-2-took-inspiration-from-one-great-bioshock-2-moment-1428993/
3. Hardcore Gamer — Giana Sisters developers on visual challenges: https://hardcoregamer.com/features/interviews/giana-sisters-developers-on-visual-challenges-upcoming-psnwii-u-releases/37010/
4. PlayStation Blog — Amy Hennig on Soul Reaver: https://blog.playstation.com/2012/10/12/behind-the-classics-amy-hennig-talks-soul-reaver-secrets/
5. Digital Trends — Mike Fitzgerald on Rift Apart: https://digitaltrends.com/gaming/ratchet-and-clank-rift-apart-interview
6. Shmuplations — Ikaruga developer interviews: https://shmuplations.com/ikaruga/
7. Vice — Henry Hoffman on Hue (part II): https://www.vice.com/en/article/the-making-of-indie-puzzle-game-hue-part-ii
8. Game Developer — Road to the IGF: Closure: https://gamedeveloper.com/game-platforms/road-to-the-igf-i-closure-i-s-tyler-glaiel-and-jon-schubbe
9. Game Developer — Programming visual effects for Lightmatter: https://gamedeveloper.com/design/programming-visual-effects-for-lightmatter
10. Inverse — Ori and the Will of the Wisps interview: https://www.inverse.com/gaming/ori-will-of-the-wisps-interview
11. Game Informer — Contrast, diving in and out of shadows: https://www.gameinformer.com/games/contrast/b/pc/archive/2013/04/04/diving-in-and-out-of-shadows.aspx
12. Game Developer — Considering light and shadow in SCHiM: https://www.gamedeveloper.com/art/considering-light-and-shadow-in-spirited-platformer-schim
13. 80.lv — SCHiM, creating a game with shadow mechanics: https://80.lv/articles/schim-creating-a-game-with-shadow-mechanics
14. Game Developer — Shady Part of Me: https://www.gamedeveloper.com/game-platforms/playing-with-light-and-dark-in-the-ambitious-debut-i-shady-part-of-me-i-

Secondary [S]:
15. Wikipedia — Effect and Cause: https://en.wikipedia.org/wiki/Effect_and_Cause
16. Kotaku — What made Dishonored 2's time travel level so good: https://kotaku.com/what-made-dishonored-2s-time-travel-level-so-good-1819596566
17. Game Informer — Giana Sisters review: https://gameinformer.com/games/giana_sisters_twisted_dreams/b/xbox360/archive/2013/04/03/switching-between-innovation-and-frustration.aspx
18. Wikipedia — Ikaruga: https://en.wikipedia.org/wiki/Ikaruga
19. Wikipedia — Outland: https://en.wikipedia.org/wiki/Outland_(video_game)
20. TheSixthAxis — Hue: https://www.thesixthaxis.com/2016/08/12/hues-shifting-colours-hide-a-delightful-puzzle-platformer/
21. Super Mario Wiki — ON/OFF Switch: https://www.mariowiki.com/ON/OFF_Switch
22. Super Mario Wiki — Flip-Swap Platform: https://www.mariowiki.com/Flip-Swap_Platform
23. Metroid Wiki — Safe Zone: https://metroidwiki.org/wiki/Safe_Zone
24. Wikipedia — Closure: https://en.wikipedia.org/wiki/Closure_(video_game)
25. Hardcore Gamer — Candle review: https://hardcoregamer.com/reviews/review-candle/237067/
26. Nintendo Life — Candle review: https://www.nintendolife.com/reviews/switch-eshop/candle_the_power_of_the_flame
27. itch.io — MothME: https://daisymazing.itch.io/mothme ; Night and Day: https://axiom-games.itch.io/night-and-day

Search-summary only [snip] (fetch refused or body missing): Celeste Core wiki pages, Unbound previews and
PCGamesN, Outland developer post and GamesRadar review, The Messenger interviews, Dying Light interviews, Zelda
Deku Stick wiki, Lightmatter reviews, Contrast reviews, Ori TV Tropes, Defiance designer diary, SCHiM
TrueAchievements — URLs given inline where used. Numbers from these are not used for tuning.

Pages that refused automated fetching: mapcore Effect and Cause breakdown (403), Unreal Engine Unbound interview
(403), metroid.fandom (402), celestegame.fandom (402), zeldawiki (403), PC Gamer Soul Reaver and Dying Light
articles (body not delivered), Nintendo Life Messenger feature (503), PCGamesN Unbound (404).
