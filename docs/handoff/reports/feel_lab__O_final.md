# Feel lab pass O, the strike is a move: final report (not signed)

Brief: `docs/handoff/briefs/feel_lab_passO_strike_as_a_move.md` (with the director's addendum after PC round N). Day by
day work: `docs/handoff/reports/feel_lab__O_PROGRESS.md`. Drafts of the final state: `previews/feel_lab/hit/new_1.jpg`
to `new_8.jpg` (README there). PC brief: `docs/handoff/briefs/feel_lab_pc_roundO.md`.

**Sahip için (Türkçe):** Bu geçiş vuruşu bir hareket olarak yeniden çizdi: kolun savruluşu, lambaya tek bir yay
gibi uzanan beden, geri tepme, bir sonraki vuruşun hazırlığı, dizin taşa indiği iniş ve sırıkla atlayışın yayı. İlk
jüri yeni hali eskisine tercih etti (heyecan 6,0'a 4,7); ikinci tur ışıkları kıstı ve ikinci jüri eskisini tercih etti
("vuruşlar sessiz, görünmüyor"). Üçüncü turda pozlar aynı kaldı; temas anına kısa ve parlak bir patlama (krem-beyaz
bir çekirdek ve çepeçevre kıvılcım çizgileri, ilk vuruşta saniyenin onda biri kadar) ve sırığın ucunun arkasında ince,
kısa ömürlü bir ışık çizgisi geri geldi. Oyunun kendisinde henüz görülmedi; sıradaki PC turu gösterecek.

## What the three rounds built

**Round 1 (the move).** Her strike is authored as full-body poses when the breath's style is on
(`LabFigure::apply_move`, `st_lab_figure.cpp`), not offsets on the jump's tuck: the snap (the tip cocked over her
shoulder, then whipped over the top onto the point, her body stretching after it), the contact (in the air one bow
from the trailing foot to the tip; on the ground a lunge; for a plant the butt driven down, stacked over it), held
but alive through the freeze (a 2 cm shake dying out), the recoil (trunk thrown back, legs through, pole rebounding),
the coil that is the next strike's wind-up while a breath holds her up, and a crossfade back to the solve. The thing
struck answers on the contact step (lantern, bell, sign kicked to their far swing within four steps). The first
strike takes fire: a tongue of the lamp's flame in its hour runs down the pole, the lamp dips and comes back, the tip
then burns in that hour and lights her hand. The landing that ends a breath: the catch (one knee on the stone, the
pole struck down beside her), the light (a line of light along the lane both ways, sparks off the stone, the lamps
beside her swell), the rise; the ribbon falls round her as embers. The ribbon keeps growing to link 16. Glows drawn
as the engine draws them; the ring of dots, the white flash ball and the bollard's dust balls out. Seven marks added
to the showpiece's script (round 2 one more: 29 now). Pops limited (every joint's step at most 1.7 x the step before)
with the snap's steps exempt for her hands and the pole, as the brief allows.

**Round 2 (the four things the first jury disliked).** The ribbon a thin band (0.058 m quads) for its first 0.9 m
and a sparse wake of embers past it, giving way over her body and over the thing struck; nothing re-grown or hung
after the landing's embers fell (the "ring over her head" was that); the freeze made the blow going in (she presses
on into the point through the frozen steps; the pole bows under the push, drawn in four parts, and springs back past
straight); a point close in front of her chest takes a jab, not the bow; the catch held 15 steps; the vault's plant
and pivot built (`figure_move_vault`, mark `s2_vault_bow` at 314). And the director's item 9: `lab_glow_gain` 0.12 on
every glow the lab hands the shell, with a test that no level of the busiest step is above 1.5.

**Round 3 (the light of the contact back).** The poses, keys, timing, landing, vault, rule, records and gain are
round 2's. Changed (`st_breath_show.h`, `.cpp`, `st_feel_lab.cpp`, `test_feel_lab.cpp`):
- **The contact's burst.** A core quad of 0.45 m (drawn about 0.30 m across) at level 12, 1.44 under the gain,
  cream-white; full from the contact step through the hit-stop, gone over six steps after it lets go (a hit with no
  freeze is held six steps). On the first strike: full on steps 126 to 133, gone at 139. If the point is within 0.50 m
  of her body's line, the burst sits past the point, away from her, by the difference (at most 0.30 m): at post 3's
  port (step 1206) it is on the lamp's far side. Sixteen sparks (fourteen for a capped pole) thrown out of it in a full
  fan at 7 to 11 m/s, each burning out in 9 to 12 steps, head and tail one short streak. The struck lamp's flame swells
  with it (to the core's 12 at the peak). The iron cap's own flash smaller, so no ball stays after the burst.
- **The trail.** The ribbon's band is the line the tip drew over its last 20 moving steps (a hit-stop's steps do not
  age it), at most 1.1 m, brightest at the tip (about 1.0 to 1.44 under the gain; round 2 was 0.3 to 0.4) and fading to
  nothing, no beads; at most 0.078 m quads at the root (a drawn line of at most 5.2 cm). The wake is round 2's.

## The juries (three blind viewers each; drafts, not the engine)

| | exciting | want to go on watching | the hit | the first strike | the landing |
|---|---|---|---|---|---|
| round 1: pass O round 1 | **6.0** | **6.0** | **6.0** | **6.3** | **5.7** |
| round 1: pass N | 4.7 | 4.0 | 4.0 | 4.0 | 3.3 |
| round 2: pass N (preferred) | **6.0** | **5.7** | **6.0** | **6.0** | 4.3 |
| round 2: pass O round 2 | 4.0 | 4.0 | 3.0 | 4.0 | 4.3 |

(The columns are the order the director gave the numbers in; the second column's name is my reading.) Round 1's
viewers named the long bow of her body into the lamp and the flame climbing onto her pole; they disliked the fat
beaded ribbon, the freeze that read as a stall, the soft landing and a ring over her head. Round 2's: "the strikes are
quiet", "hard to see", "her body sort of leans against the lamp", "only a few thin sparks show the contact", "at the
game's size the pole tip is a small dot"; of pass N they liked "the lamp bursts white with a ring of sparks" and
disliked streaks that hang for a second and more. Round 3 has not been shown to a jury. **The pass is not signed: the
owner's bar is 8, and no round came near it.**

## Measures at the close
- `make -C native/demo test JOBS=2`: green in gcc17, gcc20, clang17, clang20, asan (pops' ceilings included).
  `bash native/mock_compile.sh`: all passed (uht_lint 0 errors, 11 old warnings).
- Digests under both styles: A `687493cdf1204f21`, B `e8476e68a6db4556`, goal `34c1bfed92fb8254`, the showpiece
  `8425b391d40eb753`; planted-foot slide 0.00000 m.
- Pops (her body + cloth), style on / off: A 14+0 / 14+0, B 15+2 / 25+3, goal 0 / 0, the showpiece 28+1 / 49+14
  (pass N's off counts; ceilings 14/0, 26/3, 0/0, 49/14 unchanged).
- Glows at the busiest step (style on): the showpiece 230 at step 1690 (cap 256), B 147, goal 92, A 4; the highest
  level 1.44 in every record (the test fails above 1.5).
- `make probe_feel`: `probe_feel.json` unchanged. The showpiece record: 29 marks (pass N 21).

## Unverified until the PC round
- Whether the burst reads in the engine as a brief bright pop and not a ball that stays (it is held at full for the
  whole freeze, eight steps on the first strike).
- Whether glow quads draw over her body (the drafts assume they are not depth-tested); if they are, a lamp's flame
  behind her (z +0.2) and the burst would be hidden where her body is in front.
- Whether a lamp's flame keeps its hour's colour at the lab's gain (the lamps' own levels 6 and 12 were not changed).
- Whether the kneeling catch of the landing holds as a clear figure; whether the snap, the bow and the vault's
  silhouettes read at the game camera's size; whether the sparks draw as streaks (the director's reading of round N).
- Nothing of pass O has run in the engine; the shell line it needs (`Glow.SizeY` from `LabGlow::height`) is mock
  compiled only.

## Still weak
- The trail is a thin line that reads in the swings but has none of pass N's mass; where the tip moves slowly it is a
  dot. The ribbon's growth from link 8 to 16 is carried by a sparse wake that a viewer may not count as the ribbon.
- The press through the freeze and the pole's bow are small at the camera's size; the recoil is eased by the pop
  limiter; the coil has only 8 to 10 steps between a recoil and the next press (the rule's 30 to 34 steps from a
  contact to the next press, not changed).
- The bell's mouth glow outlasts the burst by about four steps (two discs beside each other for a moment).
- The exhale's spark cloud hangs about a second over her after the long line's landing (`new_8.jpg` cells 13 to 27).
- The rise after the landing is cut by the script's walk-off; ground strikes are a lunge of the trunk only; the
  vault's plant bows little before vertical; the weapon trail's first step leaves a short row of dots.
- The rule's numbers that hold a picture back (for the director and the owner, not changed): the hang after a link
  (feet within 6 cm over steps 122 to 152) and the chain's 30 to 34 steps from a contact to the next press.
