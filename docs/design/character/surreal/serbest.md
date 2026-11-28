# Serbest: "Ateşte gölgesi, giden kız" / "In firelight her shadow is the girl who left"

> **Sahip için:** Lale'nin kendisi gerçekçi değil, tasarlanmış ve sade: sekiz baş boyunda, yüzü birkaç düzlem
> ve iki göz kapağı çizgisi, dedesinin paltosu, ensede çift örgü halkası, boğazda kırmızı şerit, elinde sırık.
> Üzerinde hiçbir şey kendi kendine ışık vermiyor. Gerçeküstü olan tek şey **gölgesi**: Ay'ın ve güneşin (şimdiki
> saatin) altında gölgesi kendisi, sırığıyla birlikte. Ama **ateşin** (her alev başka bir saati saklar) önünde
> duvara düşen gölgesi, on sekizinde 05:30 otobüsüne binen kız: kısa ceket, tek örgü, elinde valiz, sırık yok.
> O kız Lale yürürken yürür, ama diz çökmez, vurmaz, sırık tutmaz; Lale diz çöktüğünde bir adım arkasında ayakta
> bekler. Oyuncu kızı ancak bir feneri doğru yere koyarak görür; finalde o gölgeyi otobüse bindirir.
> Fırıncı Rahmi gibi yaşayanların gölgesi her ışıkta kendileridir; karaltıların ise hiç gölgesi yoktur.

## The idea, in a sentence a stranger can say back

**"Under the moon her shadow is her; in firelight her shadow is the girl she was, with a suitcase."**
Proven in F10 (stand: her moon shadow with the pole on the right, the girl with the suitcase on the left),
F10b (run), F11 (she kneels at the lantern, the girl stands behind her on the wall) and F9 (with the baker:
both his shadows are him, hers are two people).

## Why it belongs to this story, and what the hands and eyes do

Every flame keeps the hour it was lit in; she is the one person in Saatli whose kept hour is still walking.
The town split everyone into a morning and an evening self; her split is older: the woman who came back
and the girl who left. Play: the girl is a second silhouette the player **places with light**. Move a lantern,
light a lamp, hold the pole's flame and the girl appears, shrinks or grows on a wall; some readings
(a gate in shadow, a ledge in shadow, a karaltı that only sees the girl) work only with her. The finale
is the same verb at full size: Lale sets the last flame so that the girl's shadow reaches the 05:30 bus and
does not come back. Nothing needs a paragraph: one wall, two shadows, one with a pole, one with a suitcase.

## Honesty to the light mechanic

Nothing on her emits. The only lights are the game's own: the pole's flame, a match, lamps, lanterns
(fires = kept hours) and the sun or moon (now). Rule: **a fire light is shadowed by the girl, a now light by
Lale.** Lale is still lit by fire and shadows herself under it (an identical light that falls only on her,
blocked only by her); the girl is invisible to the camera and to reflections. The shadow is ordinary
darkness, no brighter or darker than any shadow of that light, so it can never fake a pool. In Cycles:
light linking (receiver + blocker collections, `build.py` `apply_shadow_linking`). In Unreal: the girl is a
skeletal mesh hidden in game with *Cast Hidden Shadow*, on a lighting channel that only fire lights use;
Lale's body casts on the "now" channel; tested only in Cycles here. The pole never darkens a kept hour
(the girl carries no pole).

## Silhouette rules (194 px and 40 px)

- 8.06 heads (head 0.206 m on 1.66 m); long neck; the waist break at 1.05 m (0.63 H) with the hip flare of the
  coat; shoulders ~1.05 x hips.
- The braid loop is a separate mass with daylight between it and the collar: 29 px at 194, still a point at
  40 (F7). The legs show ~50 px below the hem. The pole is the longest line in every pose.
- The red band is 4 cm, flat, wound once, with no bone: by day 3-4 px, by night it only shows where a fire
  falls on her throat (F8 dusk, F6 flame half).
- The girl must be different in silhouette at a glance: no pole, no loop (one short single braid), no coat
  (a jacket to the hip, narrow jeans), a suitcase. She is never shown as a body, only as a shadow on a surface.

## Face, cloth, motion bones

- Face: a long sculpted plane (brow bar, straight nose ridge, high flat cheekbones, a firm chin), no eyes,
  only two lowered-lid marks and heavy straight brows (the left one cut by her scar). Hair pulled flat with
  combed bands, a parting, two thin temple strands. Nearer a Cycladic head than a toy; still too smooth (risk 1).
- Coat: a man's overcoat lofted from the spine; skirt on the four coat chains (`coat_fl/fr/bl/br_01..04`),
  two deep folds per side placed by hand, the vent opening into tails (run 7 cm, jump 12 cm), the fronts
  parting in motion, a darker lining showing in the gaps. Sleeves turned back one fold with a light stripe,
  the linen shirt cuff out at the wrist: the light points that make her hands read.
- Bones: braid 4 = the loop's pendulum (lags 28° in the run, lifts 65° at the jump apex, settles with one
  overshoot); strands 4 = the temple locks lift in the run; coat 16 = vent, tails, fronts (left front heavier,
  a beat late); bag 2 and astrolabe 2 = the brass disc swinging at the right hip; watch 1 = the fob on the
  left lapel. The red band gets none. **The girl's shadow uses the same skeleton** with her own mesh: legs
  and the left arm copy Lale's, the right arm holds the suitcase, her single braid has its own 3-bone
  pendulum; in kneel and strike she switches to a standing idle a step behind.

## The verbs

- run / jump / vault: loop and tails trail, the pole leads; the girl's shadow walks or runs beside her with
  the suitcase (F10b). Her shadow never jumps when Lale vaults: it stays on the ground line (a choice, untested).
- strike: two-hand sweep at 1.3 m, the gloved right hand at the butt; the girl does not strike.
- kneel and light a match: on the right knee, the bare left hand cups the lantern, the right pinches the
  match (F4); in firelight the girl stands behind her, waiting (F11).
- wind a crank / palm on a door: the same hand model (palm, four three-segment fingers, an opposing thumb);
  not posed in this round.

## Morning against evening

By day (sun = now) she is a plain figure with her own shadow; the surreal thing is absent, which keeps
mornings calm and readable (F3). At night the moon gives her own shadow and every fire gives the girl's;
the more fires a puzzle has, the more of the girl there is on the walls.

## Apart from the karaltılar and the living

A karaltı has no feet, no shadow and takes no fire; Lale has feet, a contact shadow and two shadows. The
living (Rahmi, F9) cast their own shape under every light. Only she casts someone else. The girl is never a
figure in the street, so she can never be mistaken for a karaltı.

## The tortoise

Stays a real animal, small, beside her; not in these frames on purpose. He has one shadow, always his own.

## How it would be built

- By code: the body, coat, hands, head of planes, braid and the girl's shadow mesh (`build.py`, `geo.py`);
  the baker in the same language (`baker.py`).
- At most two generator prompts (generic words), only for sculpt detail to bake on our meshes:
  1. "a woman's long narrow head as a carved limestone sculpture, eyes closed, straight nose ridge, hair pulled
     back flat, no ornament, plain studio light, neutral background".
  2. "a heavy worn charcoal-brown wool overcoat, single-breasted, deep folds, turned-back cuffs, on an invisible
     body, studio photograph".
- Real-time shading: a wool material with sheen in the cloth's own colour, a micro-normal for the weave,
  linen and brass that respond strongly to coloured pool light; ray-traced or virtual shadow maps for the
  two shadow classes; the girl's mesh is low-poly (shadow only).

## The three biggest risks

1. The figure still looks smooth and doll-like close up (F5, F6): the coat panels are thick and clean, the
   face reads as a mannequin in plain light. At 194 px it works; the turnaround does not yet feel adult enough.
2. The idea needs walls and side lights. In the kit's own frames (F1-F8) it barely shows: the lamp sits on
   the wall, so its girl falls on the cobbles where the game camera cannot see it. Level design must put fires
   on the street side; the shadow grows huge when a fire is close (F11 needed the girl a step back).
3. A big dark figure on a wall can be read as a ghost or a karaltı. The suitcase, the single braid and the fact
   that it moves with her must carry it; untested on strangers.

## One more day

Sculpt the head and hands properly (knuckles, a real thumb pad, ears under the hair), thin the coat edges
and add pockets and buttons, rebuild the kneel drape (now a stiff cone), pose the crank and the door, and make
one short animated loop of the run with both shadows on the wall: the idea lives in motion.

Files: `pipeline/_explore/lale_surreal/serbest/` (`build.py`, `geo.py`, `extra.py`, `baker.py`);
`previews/character/surreal/serbest/` (F1-F8, sheet.jpg, F9_with_baker.jpg, F10_two_shadows.jpg,
F10b_run_shadows.jpg, F11_kneel_shadow.jpg, first_look.png, parts/).
