# The rework's fights where the player meets them — the balance designer's chapter check (2026-12-02)

**Sahip için:**
1. Beş bekçinin her biri artık kendi bölümünün salonunda, o bölümün donanımıyla, dikkatli bir oyuncuya 1 dakika 20 saniye (I, II) ile 1 dakika 50 saniye (V) arasında sürüyor; düğmeye basıp duran ya da yalnızca yürüyüp vuran oyuncu hiçbirini yenemiyor (320 denemenin hiçbirinde).
2. Neden: önceki ölçümler 28 metrelik bir test sahnesindeydi, gerçek salonlar 15 metre; orada bazı bekçiler ve muhafızlar havaya vuruyor, dibine yapışan, kafasının üstünde zıplayan ya da içinden atılıp arkasına geçen oyuncuya hiç dokunamıyordu (canını hiç yitirmeden kazanılan dövüşler buldum) — bu açıkları verilerle kapattım: vuruş yalnızca ulaştığı yerden seçiliyor, yakın vuruşlar başın üstünü ve gövdeyi de tarıyor, bekçi vurmadan hemen önce bir kez daha dönüp nişan alıyor; sonra canları yeniden ayarladım.
3. Muhafızlar 40-50 saniye sürüyor; durmadan zıplayıp havada vuran oyuncu Kyoto muhafızını hâlâ çoğu zaman yeniyor (canının yarıdan fazlasını yitirerek) — bunu kapatmak bir kural değişikliği ister, kararı yönetmene bıraktım; III. bekçi (Çan Gölgesi) en yıpratıcısı: dikkatli oyuncu dövüş boyunca 19 kez iyileşiyor.

Working copy `/home/user/wt/balance` (base `6816ade`). No git command was run by this pass (the backup loop's "wip: pass Balance
(snapshot)" commits are the director's).

## 1. What was measured, and how

**The tool:** `native/demo/balance_chapters.cpp` (new; `make -C native/demo balance`, `balance_exploits`, `balance_streets`).
It plays every keeper and memory guardian **in its own chapter's arena** (Data/`probe_feel.json`, `probe_chapter2` - `5`, read
as the shell reads them) through **the game's own loop** (`stdemo::FeelLab` with st_play's `LabPlay`: the body, the strike,
the fight, Lokum and his golden shell, the hit-stop), never the sandbox. For each fight:

- **The gear the chapter assumes at that point**, read from the chapter's route header (`chapter<n>_route.txt`: `# gear`,
  `# abilities`; the chapter's bot record names the same): staff n, vessel min(n, 4), shell 1, no charms; the abilities of the
  chapters before; **the keeper's fight adds the ability its own dungeon's Memory Bell gave** (I fights 05:17 Gölge Bekçisi
  with Kor Atılması; V's gate needs the seal). Guardians are fought before their bell.
- **She starts at the arena's door** (1.5 m outside the gate on its entry side, on its floor) with a full vessel and walks
  in until the gates rise; then the player plays. The fight's length counts the loop's steps (hit-stop included) from the
  gates rising to the keeper's defeat (+30 steps) or her light out (+10); 5 minutes at most. The layout's foes are left
  out (she meets them before the door); the regions' seed is set per seed (`1000 x chapter + seed`).
- **Players:** the play check's three (`native/sandbox/play_check_players.h`, unchanged): *competent* (reads an attack a
  human's reaction after it begins, 16 - 28 steps; parries with a timing error, sigma 2 steps; dodges in her real body; sends
  projectiles back; punishes only in openings; heals when nothing can reach her for a focus), *naive* (walks up, presses
  whenever free), *masher* (presses every step). **Exploit probes** of the tool's own: *greedy* (the competent player
  striking into every tell it can prove safe), *stand@0 - 4* (walks to a spot of the arena — against the near gate, 2 m in,
  the middle, 2 m from the far gate, against it — and never moves again, striking or up-slashing whenever the keeper is in
  reach), *pogo* (jumps beside the keeper and pogoes on it whenever falling over it), *dasher* (dashes through the keeper
  whenever the dash is ready, mashes otherwise), *jumper* (jumps whenever grounded, mashes the air slash).
- **Per attack:** how long its tell runs before its first blow ("tell to blow", with the phase's quickening and V's tolls),
  and per fight how often it was used, how often it hit her, how often she met it (a parry): how often the tells are read.
- **Seeds:** 1 - 8 (the protocol), and 9 - 32 for the three core players at the end (robustness).
- **The street's act-3 foe groups** (`--streets`): the street's foes past the dungeon's seam house, joined while less than
  6 m apart, each group alone (no keeper, the level's hazards left out so that what she loses is the foes' doing), played by
  the combat lab's competent foes player (copied from `test_combat_lab.cpp`, with a climb onto a higher floor).

Deterministic (integer steps, seeds; no clock); the whole check (10 fights x 3 players x 8 seeds) takes about 1.5 minutes.

**The arenas:** keepers I - V 15.5 / 15.2 / 15.2 / 15.4 / 15.4 m between the gates; guardians 14.4 / 15.4 / 15.4 / 15.4 /
15.4 m. Every earlier balance number came from the sandbox's 28 m (keepers) and 18 m (guardians) arenas, or the combat test
chapter's 28 m hall: in a 15 m hall the keeper's blows reach across, the saws come in sooner, she is cornered sooner.

## 2. Before (the data as merged, seeds 1 - 8)

Seconds from the gates rising; medians in brackets; "flames" = flames lost / hurt / Lokum's golden shell / focus heals per
fight; "dealt" = the part of its health a losing player took (mean, max).

| fight (staff, vessel) | target | competent | naive | masher |
|---|---|---|---|---|
| I 05:17 Gölge Bekçisi (1, 1; Kor Atılması) | 60 - 90 | won 8/8, 38.6 - 90.5 (**58.3**), flames 2.8 | lost 8/8, dealt 31 % (55 %) | **won 1/8** (17.2 s) |
| II Kızıl Rüzgâr (2, 2) | 60 - 90 | 8/8, 42.2 - 79.7 (**57.8**), 1.6 | lost 8/8, 19 % | lost 8/8, 33 % (61 %) |
| III Çan Gölgesi (3, 3) | 70 - 100 | 8/8, 57.8 - 82.6 (**67.6**), 11.5 (10.6 heals) | lost 8/8 | lost 8/8 |
| IV Çark Ustası (4, 4) | 80 - 110 | 8/8, 38.6 - 49.9 (**45.5**), 3.1 | **won 5/8** (23.9 s) | **won 7/8** (19.4 s) |
| V Gündöndü'nün Gölgesi (5, 4) | 100 - 150 | 8/8, 101.5 - 157.0 (108.0), 4.0 | lost 8/8 | lost 8/8 |
| g. Saatli (1, 1) | 30 - 50 | 8/8, 44.9 - 53.9 (**51.1**), 2.1 | lost 8/8 | lost 8/8, 53 % (65 %) |
| g. Kapadokya (2, 2) | 30 - 50 | 8/8, 34.2 - 46.2 (39.2), 0.9 | lost 8/8 | **won 2/8** |
| g. Kyoto (3, 3) | 30 - 50 | 8/8, 34.5 - 51.9 (42.1), 4.9 | lost 8/8 | lost 8/8, 84 % (**98 %**) |
| g. Prag (4, 4) | 30 - 50 | 8/8, 30.9 - 56.2 (44.4), 0.8 | **won 1/8** | **won 7/8** (15.0 s) |
| g. Kuzey (5, 4) | 30 - 50 | 8/8, 34.5 - 52.0 (40.1), 1.6 | **won 1/8** | lost 8/8 |

**Exploit probes, before (seeds 1 - 8; wins, median s, flames lost of the vessel):**

| fight | pogo | jumper | dasher | standing still | greedy |
|---|---|---|---|---|---|
| I | 7/8, 32.9 s, 1.3 of 5 | **8/8, 18.9 s**, 3.5 | 3/8 | 0/8 at every spot | 8/8, 38.0 s |
| II | 0/8 | 1/8 | 0/8 | 0/8 | 8/8, 46.1 |
| III | **8/8, 109.7 s, 0 lost** | 0/8 | 2/8 | 0/8 | 8/8, 65.4 |
| IV | **8/8, 44.0 s, 0 lost** | **8/8, 17.5 s** | 2/8 | 0/8 | 8/8, 35.5 |
| V | 6/8, 163.7 s | 2/8 | 6/8, 61.2 s | 0/8 | 8/8, 86.8 |
| g. Saatli | **8/8, 20.2 s, 0 lost** | **8/8, 19.7 s** | 2/8 | 0/8 | 8/8, 36.9 |
| g. Kapadokya | 5/8 | 4/8 | 2/8 | 0/8 | 8/8, 26.3 |
| g. Kyoto | **8/8, 40.4 s, 0 lost** | **8/8, 15.3 s** | **8/8, 19.7 s** | 0/8 | 8/8, 27.7 |
| g. Prag | **8/8, 36.8 s, 0 lost** | **8/8, 15.1 s** | **8/8, 14.9 s** | 0/8 | 8/8, 32.6 |
| g. Kuzey | 8/8, 24.8 s, 4.0 | 7/8 | **8/8, 21.9 s, 0.1 lost** | **8/8 standing 2 m from the far gate (40.8 s, 2.4 lost) and in the middle (70.8 s)** | 8/8, 31.4 |

## 3. What the probes found (the risk-free wins, and why)

1. **A ring where the keeper swings at the air.** The framework keeps 3.0 m (`approach_distance`), but the melee attacks'
   `range` reached further than their boxes: the guardians' swipe was chosen up to 3.5 m and reaches 2.38 m; the Kuzey
   slash up to 3.5 m, reaching 2.98 m; the Prag press up to 3.0 m, reaching 2.58 m; III's bell slam up to 4.0, reaching
   2.98; IV's press up to 3.5, reaching 3.18. The keeper parks at 3 m and swings 56 times a fight at nothing while a staff of
   level 4 - 5 reaches its body from 3.0 - 3.15 m. A player standing still 2 m from the Kuzey arena's far gate won 8 of 8.
2. **Pressed against its body, she is never hit.** Every close blow's box began 0.3 - 0.5 m in front of the keeper's centre;
   the body itself never hurts (design 5.4). A player inside its body, or pinned with it at a gate, was out of reach.
3. **Above it, she is never hit.** The blows are low (0 - 2.2 m; IV's press 1.5 m). Riding the keeper with the pogo (her
   feet 1.4 - 2.7 m over its head) won III, IV and three guardians **without losing a flame**; the leap's and the hop's
   landings (1.2 / 1.0 m high) never reach a player jumping in place at their feet.
4. **A dash through it during the tell makes its blow cut the air.** A keeper turns to her only at a tell's first step;
   every single-tell melee blow (III's bell slam, IV's press, the guardians' swipe, press and slash) was therefore dodged by
   any dash through its body during the tell (with Kor Atılması also without a hit during the dash). Keeper I's double
   halberd already re-aims at its second tell (design: "dash through the first, parry the second").
5. **A hammered button meets the small guardians' blows by chance** (25 - 50 % of them at point-blank, under the parry's
   timing rule), and two or three such parries kneel a guardian (bars 11 - 16): every spammer win at the Kapadokya, Kyoto and
   Kuzey guardians was such a kneel.
6. **Keeper IV in its 15.4 m hall**: with both saw attacks on cooldown it has only the press at close range, one flame a
   hit; the spammers dealt its 245 in 19 - 24 s.

## 4. What changed (data only: combat.json and its compiled twin `st_boss.cpp keeper_defaults`; no rule in code)

Each change was measured on its own before the next (the scratch runs p1 - p12 of this pass); the first set that met the
targets without making another fight worse was kept, and one change that turned out not to be needed (the guardians' blows
keeping their body box to the end) was taken out again.

| where | number | before | after | why |
|---|---|---|---|---|
| every melee attack (I and V double halberd, III bell slam, IV press, the five guardians' swipe / press / slash) | `range` high end | 4.5 / 4.0 / 3.5 / 3.5 / 3.0 / 3.5 | **its boxes' farthest edge + her half width - 0.1**: 3.68 / 2.88 / 3.08 / 2.28 / 2.48 / 2.88 | finding 1: a keeper never swings from where its blow cannot reach; it walks in or uses another attack |
| I, V double halberd | slash 1 `box` (its first box) | 0.5 .. 2.2 ahead | **-0.6** .. 2.2 | finding 2 |
| I, V double halberd | slash 2 (rising) `box_to` | 0.3 .. 2.0 x 2.3 .. 3.5 | **-0.6 .. 2.0 x 2.3 .. 6.2** (V 6.4) | finding 3: the rising slash ends over its head |
| I leap and crack | the landing's box | 0 .. 1.2 m up | **0 .. 2.2** | finding 3 (a player jumping at its feet) |
| III bell slam, IV press, guardians' swipe / press / slash | the blow's first box | 0.0 / 0.0 / 0.3 / 0.0 / 0.4 .. ahead, up to 2.4 / 1.5 / 1.8 / 1.3 / 2.0 | **from -0.7 / -0.6 behind its centre, up to 6.0 / 5.4 / 4.8 / 4.6 / 5.0**; the box still ends where it ended | findings 2 and 3: the weapon raised over the head (the tells' own poses: bell_lift, press_raise, swipe_raise, crouch_raise) comes down over the body into the old blow |
| the same seven blows | the tell | one tell of 60 / 66 / 48 / 60 / 57 steps | **the same total in two tells: main + a 12-step re-aim** (the same pose) | finding 4: the keeper turns to her at the re-aim; a dash through it in the main tell no longer leaves the blow cutting the air (one in the last 0.1 s still does: a skill). Readability holds: the two tells count whole (`boss_tells_are_readable_for_a_person`) |
| the Saatli guardian's hop | the leap | a move beat (no box) | **an active beat: a box over its head (-0.7 .. 0.7 x 2.0 .. 4.4), 1 damage, not parryable**; the landing 0 .. 2.0 m up (1.0) | finding 3: it hops up into a pogo rider (the chapter I guardian lost 8/8 to it riding, 0 flames) |
| IV press | `heavy` | no | **yes** (2 flames) | finding 6: the blow a spammer at its feet eats (the competent player meets or avoids it: 0.8 hits a fight) |
| the Kapadokya and Kyoto swipes, the Prag press, the Kuzey slash | `parryable` | yes | **no** | finding 5: the masher's wins were kneels from chance parries; the competent player hardly parried these (it never kneels the Kapadokya guardian; the Prag press 0.6 parries a fight); each guardian keeps something to meet or send back (the Kyoto arrival slash, the Prag spanners, the Kuzey lunge and orbs; the Saatli swipe stays parryable: chapter I teaches the parry) |
| keepers | `health` | 100 / 105 / 480 / 245 / 1200 | **118 / 140 / 600 / 500 / 1200** | the competent player's median inside each band in the chapter's own hall (II 140: 135 measured the same, but at 135 the chapter bot's record could not be made, see 6) |
| guardians | `health` | 135 / 95 / 175 / 210 / 430 | **110 / 100 / 150 / 200 / 410** | the same, the guardians' band 30 - 50 s |

Not changed: her strikes and every number of hers, the staff, the energy, the wave, the vessel, the parry rule and window,
the kneel, the poise numbers, the phases, every tell's total length, every recovery, the projectiles, the foes (the street's
groups were measured, not tuned: section 7), the arenas.

**Tried and not taken** (measured, worse): heavy swipes for the Saatli guardian and heavy bell slam for III (the competent
player then lost 3 of 8 to each); the guardians' blows covering the body to their last step (no gain over the first box
alone); the Kyoto guardian's ring wave only from 2.4 m (the masher then won: the floor wave was what killed it); the Kyoto
bar 16 -> 12 (the masher knelt it more: 5 of 32); the Kyoto arrival slash over its head (it hit the competent player more
than the mashers); the Kapadokya guardian at 110 - 120, its float lowered, more embers (the competent player slower or
losing, the masher still 2/8 until its swipe stopped being parryable).

## 5. After (the committed data)

**Seeds 1 - 8 (the protocol) | seeds 1 - 32:**

| fight (staff, vessel) | target | competent, seeds 1 - 8 | competent, 32 seeds | flames lost / heals a fight | naive | masher |
|---|---|---|---|---|---|---|
| I 05:17 Gölge Bekçisi (1, 1) | 60 - 90 | 8/8, 34.4 - 105.2 (**77.3**) | 32/32, **80.2** | 4.7 / 3.8 | lost 32/32, dealt 24 % (53 %) | lost 32/32, 35 % (71 %) |
| II Kızıl Rüzgâr (2, 2) | 60 - 90 | 8/8, 67.0 - 97.1 (**75.7**) | 32/32, **77.8** | 2.9 / 2.1 | lost 32/32 | lost 32/32 |
| III Çan Gölgesi (3, 3) | 70 - 100 | 8/8, 70.7 - 98.6 (**85.9**) | 32/32, **87.7** | **20.6 / 19.2** | lost 32/32 | lost 32/32 |
| IV Çark Ustası (4, 4) | 80 - 110 | 8/8, 71.4 - 107.5 (**90.0**) | 32/32, **87.8** | 7.9 / 7.1 | lost 32/32 | lost 32/32 |
| V Gündöndü'nün Gölgesi (5, 4) | 100 - 150 | 8/8, 101.9 - 121.5 (**111.1**) | 32/32, **109.1** | 7.9 / 6.9 | lost 32/32 | lost 32/32 |
| g. Saatli (1, 1) | 30 - 50 | 8/8, 40.2 - 47.4 (**42.4**) | 32/32, **41.6** | 0.0 / 0.0 | lost 32/32 | lost 32/32 |
| g. Kapadokya (2, 2) | 30 - 50 | 8/8, 40.9 - 57.9 (**49.0**) | 32/32, **46.9** | 1.6 / 0.7 | lost 32/32 | lost 32/32, 75 % (89 %) |
| g. Kyoto (3, 3) | 30 - 50 | 8/8, 26.9 - 63.1 (**41.1**) | 32/32, **46.0** | 4.7 / 3.8 | lost 32/32 | lost 8/8; **won 2 of 24** on seeds 9 - 32 |
| g. Prag (4, 4) | 30 - 50 | 8/8, 38.9 - 57.2 (**48.5**) | 32/32, **45.6** | 0.9 / 0.5 | lost 32/32 | lost 32/32 |
| g. Kuzey (5, 4) | 30 - 50 | 8/8, 39.0 - 47.2 (**40.8**) | 32/32, **42.8** | 1.2 / 0.9 | lost 32/32 | lost 32/32 |

Every competent median is inside its band on seeds 1 - 8, on 9 - 32 and on all 32; the naive player and the masher lose
all 80 fights of the protocol and 638 of the 640 fights over 32 seeds (the two: the Kyoto masher on seeds 9 and 32, each
after 3 - 4 chance parries of its arrival slash and one kneel). Keeper I in the combat test chapter's 28 m hall (its record,
same player, seed 1): 96.7 s.

**Exploit probes, after (seeds 1 - 8):**

| fight | pogo | jumper | dasher | standing still (5 spots) | greedy |
|---|---|---|---|---|---|
| I | 5/8, 39.0 s, **3.9 of 5 lost + golden** | 1/8 | 1/8 | 0/8 | 8/8, 47.5 s |
| II | 0/8 | 0/8 | 0/8 | 0/8 | 8/8, 66.5 |
| III | 1/8 (136 s) | 0/8 | 0/8 | 0/8 | 7/8, 71.0 |
| IV | 0/8 | 1/8 | 0/8 | 0/8 | 8/8, 70.5 |
| V | 0/8 | 0/8 | 2/8 (7.8 of 8 lost) | 0/8 | 8/8, 86.7 |
| g. Saatli | 0/8 | 2/8 (4.8 of 5) | 0/8 | 0/8 | 8/8, 27.5 |
| g. Kapadokya | 0/8 | 3/8 (5.8 of 6) | 2/8 (5.8 of 6) | 0/8 | 8/8, 29.3 |
| g. Kyoto | **8/8, 34.4 s, 3.5 of 7** | **7/8, 13.7 s, 5.1 of 7** | **5/8, 17.9 s, 6.1 of 7** | 0/8 | 8/8, 30.7 |
| g. Prag | 2/8 (7.5 of 8) | 0/8 | 0/8 | 0/8 | 8/8, 30.6 |
| g. Kuzey | 0/8 | 0/8 | 0/8 | 5/8 in the middle (7.3 of 8 lost); 0/8 elsewhere | 8/8, 35.1 |

No probe wins any fight any more without losing at least half its flames (the closest: the pogo on the Kyoto guardian,
3.5 of 7, and on keeper I, 3.9 of 5 with Lokum's golden shell). What is left is in section 9.

**How often the tells are read** (the competent player; uses / hits / parries a fight; before -> after; "tell to blow" is
the anticipation before the first blow, with the later phases' quickening):

| fight | attack | tell to blow (s) | before | after |
|---|---|---|---|---|
| I | double halberd | 0.47 - 0.55 | 8.4 / 1.0 / 3.8 | 9.4 / 2.3 / 4.0 |
| I | leap and crack (the landing 1.45 s after its tell) | 1.38 - 1.45 | 18.6 / 0.0 / 0 (+1.1 shock waves) | 23.6 / 0.1 / 0 (+1.0) |
| I | lunge | 0.59 - 0.70 | 2.6 / 0.5 / 0.4 | 4.8 / 1.5 / 1.4 |
| I | shadow orbs | 0.60 | 2.8 / 0 / 0 | 4.3 / 0 / 0 |
| II | fire columns / ember rain / gust dive | 0.43 - 0.50 / 0.40 - 0.48 / 0.45 | 0.9 / 0.5 / 0.3 hits | 0.9 / 1.3 / 0.3 hits |
| III | chime arrival | 0.57 - 0.66 | 24.0 / 7.9 / 10.5 | 31.9 / **11.9** / 14.3 |
| III | bell slam | 0.43 - 0.50 | 13.9 / 3.5 / 4.3 | 17.1 / **7.9** / 5.8 |
| III | ring wave | 0.45 | 9.3 / 0 / 0 | 9.5 / 0 / 0 |
| IV | saws (wheels, pairs) / spanners | 0.40 / 0.40 - 0.48 | 2.9 saw, 0.3 spanner hits | 6.0 saw, 0.4 spanner hits |
| IV | gear press | 0.47 - 0.55 | 5.1 / 0 / 0.5 | 8.9 / 0.8 / 0.9 |
| V | double halberd / lunge / chime arrival | 0.33 - 0.55 / 0.43 - 0.70 / 0.47 - 0.66 | 2.0 / 0.3 / 1.4 hits | 4.3 / 0.9 / 3.0 hits |
| g. Saatli | swipe / hop (its landing 0.9 s after the tell) | 0.40 / 0.40 (the leap's box) | 22.5 / 2.1 / 0.3; hop 0 | 8.4 / 0 / 0.1; hop 0 |
| g. Kapadokya | swipe / columns / embers | 0.40 / 0.50 / 0.40 | 0.5 / 0.3 / 0.1 hits | 0.4 / 1.0 / 0 hits |
| g. Kyoto | chime arrival / swipe | 0.66 / 0.40 | 2.8 / 2.0 hits | 1.8 / 1.1 hits |
| g. Prag | gear press | 0.50 | 0.1 hits | 0 |
| g. Kuzey | single slash / lunge | 0.40 - 0.48 / 0.51 - 0.60 | 0.4 / 0.9 hits | 0.5 / 0 hits |

No tell is under 0.4 s but a combo's second blow (I's and V's rising slash, 0.25 s) and the later phases' quickening (V's
halberd 0.33 s at its last tolls, as designed); the re-aim tells are the last 0.1 s of a tell, counted whole.

## 6. Records re-made and re-pinned (each with its own tool; why)

| record | tool | before | after | why |
|---|---|---|---|---|
| combat lab `keeper` | `make -C native/demo combat_lab_records` | `edfb2726b63c6292` | `ca5f30d656d96614` | keeper I's health and blows (the same competent player, seed 1: 96.7 s in the 28 m test hall, hurt 4) |
| combat lab `dungeon` | same | `28f46c662a41fde6` | `6485fb5cb819d9ed` | the Saatli guardian's health, swipe and hop (61.1 s of record) |
| combat lab `death` | same | `53ecae4ea9175513` | `bcbe89bd14d3feb4` | no keeper fights in it, but her wake resets the world, which writes the keepers' new full health into the state the digest folds (same steps: 1837) |
| the first combat record (`native/demo/play_first_record.txt`) | `make -C native/demo play_record` | `c43c834bfb2b6dff` | `b21dbfb04542e09e` | the same cause: its test strip carries the Saatli guardian's arena and her wake resets it to 110 (same keys, same 3303 steps; its probe file unchanged) |
| chapter I | `make -C native/demo chapter_record` (also `Data/chapter1_replay.txt`) | `f0aec0be1b0e640f` | `69acb9a5d77b14df` | its guardian and keeper (14704 steps, 122.5 s of play, no death) |
| chapter II | `make -C native/demo chapter_records` | `42db39833827db33` | `f587265b2cef13f8` | its guardian and keeper (17249 steps, 1 death at Kızıl Rüzgâr; 2 before) |
| chapter III | same | `ac0a40b76fa32f3c` | `7d3a7316b1f5202c` | (18495 steps, no death) |
| chapter IV | `make -C native/demo chapter_records_b` | `f5e97f5a8a5e494f` | `e991f9c6e744b6de` | (14897 steps, no death) |
| chapter V | same | `31fdb1f35b0c368f` | `5a51007011d05dfc` | (22196 steps, no death) |

Pinned in `native/demo/Makefile` (`DIGEST_LAB_KEEPER`, `_DUNGEON`, `_DEATH`, `DIGEST_CHAPTER1` - `5`, `DIGEST_PLAY_FIRST`),
`native/demo/test_combat_lab.cpp`, `native/demo/test_chapters.cpp` and `native/demo/test_play.cpp`, the old digest written beside each. The routes and the chapter files the targets
rewrite came out byte for byte the same. **Not moved:** the four lab records (probe_lab: `d7c27cca8c3a693b`,
`49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f`), the combat lab's `foes`, `lokum` and `forge` records.

**Keeper II at 140, not 135:** at 135 (measured equal: median 73 s) the chapter bot's chapter II cascade ended stranded —
after Kızıl Rüzgâr it slammed into the underground passage, pogoed off a moth up through the slab's hole and found no plan
back to the hole 6 m behind it (section 8). 130 and 140 both let it finish; 140 was taken (inside the band, 77.8 s).

**The tests and scripts that follow the data** (each with its reason in a comment): `native/tests/test_boss.cpp` (the two
health tables; 05:17's halberd boxes -0.6 and 6.2; its landing 2.2 m), `native/sandbox/scripts/keeper_golge_parry_lunge.txt`,
`keeper_kizil_ruzgar.txt`, `keeper_can_golgesi.txt`, `keeper_cark_ustasi.txt` (their "the health went down" checks name the
new full health), `keeper_muhafiz_saatli.txt` (re-authored from the play check's competent player, seed 8: 42.2 s, not hurt;
its gates and reward checks kept).

## 7. The street's act-3 foe groups (the competent foes player, seeds 1 - 8; the foes were not changed)

| chapter | group | start | cleared | in s (median) | flames lost a run (max) |
|---|---|---|---|---|---|
| I | the arcade: a moth pair and a beetle | 141.9, 0 | 7/8 | 9.5 - 12.5 (12.5) | 0.1 (1) |
| II | the passage under the rock: a moth pair and a beetle | 151.8, -3.3 | 8/8 | 5.8 - 7.9 (6.0) | 0.1 (1) |
| III | the torii corridor: two beetles and a moth | 139.6, 0 | 6/8 | 6.1 - 13.4 (10.1) | 0.1 (1) |
| III | the echo gallery: a moth pair and an elder moth | 153.0, 0 | 8/8 | 7.9 - 9.9 (8.0) | 0.0 (0) |
| IV | the alleys' terraces: a crow, an elder crow, an elder beetle, a beetle | 136.0, 0 | 8/8 | 8.2 - 17.7 (8.2) | 0.4 (3) |
| V | the point and the cleft: four moths and an elder moth | 141.2, 0 | 8/8 | 10.9 - 15.9 (11.1) | 0.9 (1) |

The groups cost a competent player 0 - 0.9 flames each (the runs not cleared stall on a flyer the foes player cannot reach,
not on damage). The owner asked for "mobs that matter": for a careful player act 3's groups barely do. No target was set for
them, so nothing was tuned; what would make them press is in section 8.

## 8. Findings for the content pass (not edited: the chapters are theirs)

1. **The halls are 15 m wide, and that is fine** — but every fight's balance now depends on it: a later change of an
   arena's width moves its fight (the same keeper took 58 s in its hall and 83 s in the 28 m test hall before this pass).
   Re-run `make -C native/demo balance` after any arena change.
2. **The Prag guardian's room has a ceiling at 4.75 m over its east third** (the entry ledge 342.4 - 348.8 at 5.2 m): her
   jump there is cut to 3.4 m of rise. Not unfair (the guardian's spanners still reach her; she cannot strike it from the
   ledge), but the competent player's jump-dodges fail there; worth knowing when the room is dressed.
3. **The chapter bot can be stranded above II's underground passage** (seen at keeper II = 135): a pogo off a moth lifts her
   out through the broken slab, and its planner has no plan that walks back 6 m to the hole. A player simply walks back;
   the planner could fall back to its previous waypoint when stuck.
4. **The act-3 groups are mild** (section 7). If they are to matter: an elder in every act-3 group (only III's gallery and IV's
   alleys and V's point have one), or a group placed where the geometry presses (I's group stands just past the low arcade,
   II's in the passage — both fine places; III's torii group could meet her inside the corridor's 2.2 m ceiling, V's cleft
   moths over the hoist).
5. The chapter I arcade group's foes player starts on the arcade's floor: its moths sit past the arcade's 1.62 m ceiling,
   so the arcade itself is not a fighting place (as designed: the ember dash's trial).

## 9. What is still weak (said plainly)

- **Jump-mashing still beats the Kyoto guardian 7 times in 8** (13.7 s, losing 5.1 of 7 flames), the Kapadokya guardian 3
  in 8 and the Saatli 2 in 8; **dash-mashing with Kor Atılması** beats the Kyoto guardian 5 in 8 and the Kapadokya 2 in 8.
  Not risk-free (each loses more than half its vessel), but they are mashing wins against the small guardians. Why: the
  air slash (4 / 6 / 10 steps) out-damages the ground combo and floats over a third of these guardians' attacks (the Kyoto
  ring wave and arrival slash are low); the dash's 15 invulnerable steps in every 50 pass through a blow by chance. A data
  answer would need a fourth attack (an anti-air) per guardian, against the design's "two or three attacks each"; a rule
  answer would touch her air slash or the dash's invulnerability (every chapter's feel). Left for the director.
- **The pogo on the Kyoto guardian wins 8 of 8** at 34.4 s losing 3.5 of 7: its arrival slash and ring wave cannot reach
  above it; only its swipe does. Not risk-free; a fast, risky way, as the pogo should be.
- **Keeper III is the most punishing fight per second**: the competent player is hit every 4.3 s and heals 19 times a fight
  (it never lost in 32). Its bell slam, now over its head, is met or escaped only by backing off early (the competent
  player is hit by it 46 % of the times it comes, 25 % before). If the owner finds III too harsh, the first lever is the
  bell slam's top (6.0 m -> 4.6 m), at the cost of the answer to the pogo (which won III 8/8 without a hit before).
- **The Saatli guardian never hits the competent player now** (0 flames in 32 fights; 2.1 before): its hop's box over its
  head made that player stop jump-dodging near it, and on the ground it reads every swipe. A human jumping over the hop is
  hit; the bot does not. The fight is 41.6 s, in its band.
- **Standing still in the middle of the Kuzey room wins 5 of 8** (7.3 of 8 flames lost): its slash is at the edge of its
  reach there. Not risk-free.
- The competent bot is still a bot: exact dodges once it has read an attack; a human loses more flames than these tables say.
- The two Kyoto masher wins of 32 (chance parries of the arrival slash, then a kneel).

## 10. Checks (`nice -n 10`, at most 2 jobs, builds in the working copy's own build folders)

| check | result |
|---|---|
| `make -C native test` (six configurations) | all passed: gcc17, gcc20, clang17, clang20, asan, libcxx 562 tests each, 0 failed; 50 core headers alone; lint 96 files, 0 findings |
| `make -C native combat-test` | 149 tests, 0 failed (`boss_data_defaults_equal_combat_json`: the compiled defaults equal the file) |
| the play check (`make -C native play-check`, `python3 native/sandbox/play_check.py --seeds 8 --scripts <scratch>`) | every naive and masher fight lost (160 of 160); all 240 fights' scripts replay to their players' digests. Its competent times are the sandbox's (28 m / 18 m stand-in arenas, no Lokum), not the chapters': I 107.5 s, II 100.7, III 117.2 (lost 2 of 8 there), IV 207.5, V 118.2; guardians 41.8, 53.5, 52.3, 52.0, 52.8. The chapters' own halls are the measure (DIRECTOR_NOTES §71) |
| `make -C native/demo test JOBS=2` (five configurations) | all passed (gcc17, gcc20, clang17, clang20, asan; the levels' 110 tests and `build.py 1 - 5 --check`): every record at its digest - the four lab records `d7c27cca8c3a693b`, `49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f` (not moved), the first combat record and the six combat lab records and the five chapter records at the digests of section 6; play 26 / 226, combat lab 14 / 128, replay 7 / 275. (A first run stopped at the first combat record's old pin: it was re-made and pinned, section 6, and the whole suite run again.) |
| `native/lint_core.py` | Core 96 files, 0 findings; Shell/Demo 21 files, 0 findings |
| the tool itself | `balance_chapters` builds warning-free under the lab's flags with gcc20, clang17 and clang20 and gives the same fights and digests under gcc20 and clang20 |

## Files

New: `native/demo/balance_chapters.cpp` (the tool), this report. Changed: `Sunturn/Content/Sunturn/Data/combat.json`,
`Sunturn/Source/Sunturn/Core/st_boss.cpp` (the compiled defaults), `Sunturn/Source/Sunturn/Core/st_boss.h` (a comment),
`native/tests/test_boss.cpp`, `native/sandbox/scripts/keeper_golge_parry_lunge.txt`, `keeper_kizil_ruzgar.txt`,
`keeper_can_golgesi.txt`, `keeper_cark_ustasi.txt`, `keeper_muhafiz_saatli.txt`, `native/demo/Makefile` (the balance
targets; the re-pinned digests), `native/demo/test_combat_lab.cpp`, `native/demo/test_chapters.cpp`,
`native/demo/test_play.cpp`, `native/demo/chapter1_record.txt` - `chapter5_record.txt`, `native/demo/play_first_record.txt`,
`Sunturn/Content/Sunturn/Data/chapter1_replay.txt`, `combat_lab_keeper_replay.txt`, `combat_lab_dungeon_replay.txt`,
`combat_lab_death_replay.txt`.
