# Ters Lale — çan / the bell (yön taslağı, 2026-11-28)

> **Sahip için.** Lale'nin kendisi dedesinin paltosu: belde kemerle toplanmış, aşağıda bir ters lale
> çiçeği gibi çan açan bir palto. Yüz küçük ve sade (kalın düz kaşlar, inik göz çizgileri, burun sırtı); kim
> olduğunu çan, ensedeki örgü halkası, boğazdaki kırmızı şerit ve elindeki uzun sırık söylüyor. Asıl buluş
> paltonun **astarı**: açık, inci renginde bir saten. Koşarken, zıplarken ya da dönerken palto ön tarafından yaprak
> gibi açılıyor ve içindeki astar, sırığın ucunda taşıdığı alevin saatinin rengini alıyor: tan öncesinin
> serinliği, öğlenin soluk altını, gün batımının kehribarı. Astar kendi ışığını vermiyor, yalnızca o
> alevin ışığını yansıtıyor. 194 piksellik oyun boyunda gece "uzun paltolu, örgülü, elinde ışıklı
> sırık olan bir kadın" olarak okunuyor. En zayıf yanı yakın plandaki yüz: pürüzsüz ve bir mankene yakın.
> Kapakta kibrit alevi görünmüyor. Fırıncı Rahmi aynı dilde bir "somun": karnı, beyaz takkesi, önlüğü var
> ama önlüğü henüz havlu gibi duruyor.

**The idea, in one sentence a stranger could say back:** *a woman who is her grandfather's coat, hung like
a drooping tulip; when she moves the coat opens like a flower and its inside shows the colour of the
flame she carries.*

## 1. Silhouette rules
- **At 194 px (measured 191 px in F1):** three shapes plus a point. (1) A **bell**: narrow belt at
  1.04 m (0.63 of her height), flaring to a 0.60 m hem 0.42 m above the ground, with about 50 px of
  trouser and boot below. (2) The **loop** at the low nape, a 0.235 m teardrop of doubled braid, held off
  the collar. (3) The **pole**, 1.80 m, with a visible flame bead. Plus a red point at the throat.
  Shoulders 0.34 m against a 0.36 m hip: the bell answers the coat's shoulder, never a greatcoat column.
- **At 40 px (F7, bottom row):** the bell triangle on two legs, the loop as a knob behind the head, and the
  pole line. All five poses read. The red point is lost at 40 px; I would not rely on it there.
- **The bell never reaches the ground** (karaltı rule). In the kneel the hem only rests on the cobbles
  behind the planted knee.

## 2. The face
A long reduced head, 0.205 m (8.1 heads): face plane, a sharp nose ridge, a brow bar, cheekbone planes,
shadowed sockets with two short dark slits (lowered lids, never open eyes and never lit points), and **her
heavy straight dark brows** as the one mark that is hers (LALE 1.2). The hair is pulled back flat (matte,
with faint combed ridges) into the wick tie. The collar stands up at the back (6 cm) and opens in a V at the
front so that the red band shows. Honest verdict: in plain light (F6, left) it sits between Brancusi and a
shop mannequin. The skin is too smooth and the neck still reads as a tube. It works best in the single
low flame (F6, right), which is where the game shows it.

## 3. The cloth, and which springs move what
The coat is one lofted shell, wool outside and the lining inside (Solidify, material offset). The fronts
are open from the collar in a V, the belt closes them at the waist, and below the belt they part again.
Every pose is authored (`CLOTH` in `build.py`: trail, flare, front gap, vent, tail lift, length, petal hinge):

| bones | use |
|---|---|
| **coat 16** (fl/fr/bl/br × 4) | The fronts, `coat_fl`/`coat_fr`, are the **petals**: each turns about its side seam (keyed: stand 9°/5°, run 112°/70°, jump 120°/105°, strike 80°/45°, kneel ~0). The run opens the near front back along her side so the lining faces the camera. The back pair, `coat_bl`/`coat_br`, are the **vent tails**, lifting up to 22° in a run. The flare grows to 1.5× at a jump's take-off. The coin-heavy `coat_fl` lags a beat (LALE 5.3). Springs add lag only, limit 25° about the key. |
| **braid 4** | The loop is a 0.25 m pendulum from the wick tie: 35 % gravity bias, a slow swing, never streaming |
| **strands 4** | Modelled, but shown only in close shots: at 194 px they read as cables on the cheeks |
| bag 2, astrolabe 2, watch 1 | Not modelled in this draft (the evening body carries no bag). The astrolabe would hang at the right hip, outside the bell. |

The bell's hem lip rolls outward for its last 6 %, so a thin line of lining shows round the hem in every
pose. The cuffs are turned back one fold to show the striped sleeve lining (the light points at her wrists).

## 4. The accent, and the light (the mechanic stays honest)
- **Red:** a narrow #922B2F band, loosened to the collarbones (evening). It has no bones and never flies.
- **The lining:** #BFB5A4, a pale warm satin (roughness 0.40, anisotropic sheen). **It emits nothing.**
  It shows the hour because it is a pale reflector cupped round her own carried flame. The pole's flame is a
  real light (4 W point in these frames, ≈ 1/40 of the street lamp, its visible bead 3 cm), with the
  colour of the hour it was lit in. In F8 the same body stands in three pools: the lining and the hem lip go
  cool lavender-grey, then white-gold, then amber, by reflection only. The player gets one extra cue from
  this. When she runs, the flash of colour inside the coat says which hour is on her pole, even when the
  flame itself is a 2 px bead. In the engine: one dynamic point light per carried flame (attenuation
  radius ≈ 1.2 m, shadows on), and the lining a plain two-sided PBR satin. There is no emissive term, no
  colour parameter fed from gameplay, and no post effect.
- **Shadow:** she casts one in every frame (F1, F2, F8, F9).

## 5. What is surreal, and why it belongs here
Only proportion and cloth: a coat too big for her that hangs and opens like a flower's bell, and a lining
that turns out to hold the hour. The crown imperial (*ters lale*, "the weeping bride") is a grief flower of
Anatolia, and her name is Lale. In this town people have come apart from their evening selves. A woman who
wears her dead grandfather's coat as a flower turned to the ground is the story's mourning, carried
without being shown. There is no tulip motif or print anywhere; the flower is only in the silhouette.

## 6. How each verb reads (F7 and the look-dev sheets)
- **Run:** the near petal swings back and shows a pale wedge at the knee, the tails lift, the pole leads
  tip-up. This is the strongest picture of the direction (F2).
- **Jump:** the bell opens into a wide flower, the lining shows on both sides, and the loop lifts (look-dev v2).
- **Vault:** not posed. It would be the jump's flower turned on its side over the post.
- **Strike:** a long lunge, both fists on the pole, the near petal opening at 80°.
- **Kneel and light a match:** the right hand pinches, the left hand cups the lantern, and the coat rests on
  the cobbles behind her. The match flame does not show in F4 (it is the kit's 4.5 mm flame at draft scale,
  behind the lantern door). This is an open fault.
- **Wind a crank / lay a palm on a door:** not posed. The hands are built for it: a palm, four
  three-segment fingers and a thumb, posed per verb as grip, pinch, cup, relax or open.

## 7. Morning against evening
The same coat. **Morning:** buttoned to the second button, so the fronts are closed and no petal opens;
the braid is tucked into the collar (no loop); the collar is down; the scarf is high. The silhouette is a
closed bell, quieter and without colour. **Evening:** everything shown here. The colour inside the coat is
only there in the evening, when she carries a flame. This is the split premise made visible.

## 8. Apart from the karaltılar, and from the living
- **Against a karaltı:** a karaltı clings and pools on the ground. She flares at the hip and stops at the
  knee, with feet, a shadow, warm light on her, the loop, the red point and the line with a light.
- **Against the living (F9):** Rahmi is a **loaf**: a round belly under a white apron plane, a low flat white
  cap, a grey moustache, bare floured forearms. He has no bell, no loop, no pole and no lining. Townsfolk in
  this language are each one mass plus one pale garment that only receives light. Only Lale's cloth opens
  and holds the hour. His apron still hangs like a towel; it needs a proper apron cut.
- **The tortoise** stays a real animal, small and naturalistic beside her. I did not put him in the cover.

## 9. How it would be built for the game
By code (as here): the coat shell, belt, collar, lip and lining (lofted, with the material split by Solidify),
the loop, the band, the boots, the pole. Generator help, at most:
1. *"stylised adult female head, long oval face, flat planes, sharp straight nose, heavy straight dark
   eyebrows, lowered eyelids, hair pulled back tight, matte stone-like finish, no makeup, sculpture not doll"*
2. *"two realistic adult hands, long fingers, short square nails, separate fingers, neutral relaxed pose,
   matte skin"*

Shading in a real-time engine: wool with a sheen lobe; the lining as satin with anisotropy and two-sided
lighting. The coat's back faces must be lit as the lining, not culled. Moving lights are only real lights.
Shadow-casting is on for the carried flame (≈ 1.2 m radius) so that the lining's colour is cast by it.

## 10. The three biggest risks
1. **The face is a mannequin.** The reduced head is not yet adult enough in plain light. A stranger may say
   "a doll" or "a shop dummy".
2. **"A woman in a dress":** the bell might read as a skirt, a period frock or a costume, and lose the
   man's overcoat and 2004. The coat needs pockets, buttons and wear.
3. **Naming:** a cape flaring in a jump can call up the robe-and-cloth games. I kept a hem above the knee,
   arms and hands, no hood and no flying red. The run is the picture to test.

## 11. With one more day
Sculpt the face's planes properly (temples, the mouth, the eyelids) and give the skin a matte, lightly
mottled finish. Add pockets, horn buttons and the cuff wear. Make the match visible in the cover with a
larger flame and a hand turned towards the camera. Cut a real apron for Rahmi. Rig the 16 coat bones and
play a run cycle to check that the petals open and close without popping.

Files: `pipeline/_explore/lale_surreal/ters_lale/{build.py, geo.py, lookdev.py}`;
`previews/character/surreal/ters_lale/` (F1–F9, first_look.png, sheet.jpg, lookdev/).
