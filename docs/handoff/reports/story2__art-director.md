# Report: art director (workflow sunturn-story-art-v2, 2026-11-27)

ART DIRECTOR REPORT: "Suskun dünya, konuşan ışık" (2026-11-27)

Files written:
- /home/user/myfirst2dgame/docs/ART_DIRECTION.md: a full rewrite, with a Turkish owner summary at the top.
- /home/user/myfirst2dgame/docs/TECH_SPEC.md: only §6.1, §6.2, one bullet of §7, §8, and a new dated bullet in §9.6.
- /home/user/myfirst2dgame/docs/STYLE_DECISION.md: a short dated note, Turkish first, then English.
- /home/user/myfirst2dgame/docs/design/LOOK_FRAME_BRIEF.md: new file, with a Turkish owner section.

I ran no git commands that change state, and touched no other file. I rendered nothing: every visual target below is a specification that has not been tested.

== THE LOOK IN TEN LINES ==
1. A hushed, worn, real world: earth, ash, bone, olive, rust. The colour belongs to the light.
2. People are adults at about 7.5 heads. They are small in frame, and emotion is carried by posture, hands and the angle of the head, not by faces.
3. Materials have been used for decades, and every piece of wear has a cause: a step dished by feet, brass polished by hands, soot above every lamp, mends made by other hands.
4. The world's base colours stay under a chroma ceiling. Saturation is allowed only in the sky at the great hours, in fire, in practical lights, and in the hour-light.
5. Every frame has one readable key light. Shadows take the colour of the sky. Practical lights really light the walls around them.
6. Night is dark and legible, with frame-brightness targets given in OKLab L.
7. The camera behaves like a film camera, not a miniature: the near layer stays sharp, and the soft foreground comes from framing pieces placed close to the lens, not from a huge sensor.
8. Three layers of detail in every frame: the large read, life at hand scale, and one placed "secret" per screen-width. At least 30 % of each frame is quiet surface.
9. Interactables are found by light, by hand-polish, by motion and by Lokum's attention. Accent paint on interactables is retired.
10. The hour-light is the one loud thing: a candle-warm flame, glass in the band colour, a 70/30 pool light with falloff, and real dust turning in it. Never a globe, a ring, an edge or darkening.

== CHROMA AND PROPORTION NUMBERS ==
Colour is measured as OKLCh chroma (C) and OKLab lightness (L).
- **World surfaces (non-metals):** C ≤ 0.065 on 98 % of base-colour texels.
- **Cultural accents:** C ≤ 0.11, each at most 2 % of the frame and all together at most 5 %.
- **Aged metals:** C ≤ 0.10.
- **Lale's scarf:** madder red #922B2F (L 0.45, C 0.14, hue 23°). It is the only surface above C 0.11 in the game.
- **Base-colour value range:** sRGB 30–235 (240 only on top faces of snow and lime wash).
- **Separation rule:** any colour with C > 0.05 stays at least ΔE_OK 0.10 away from the scarf and from every band colour. I checked this by script on all swatches; I darkened two reds (IX tile and XII cabin) to meet it.
- **Final-frame chroma:** by day, 95 % of pixels C ≤ 0.09. By night, up to 0.15 within 3 m of a warm practical, 0.07 elsewhere.
- **People:** adults 7.5 heads (older people 7–7.25); an adult head is never more than 1/7 of the body. Hand length is 0.75 × head height. No enlarged eyes.
- **Lale:** 1.66 m, which puts her at 18 % of frame height. Children have real proportions at 5–6 heads.
- **Lokum:** Testudo graeca, 0.38 m shell (a deliberate stylisation) and 0.17 m high. His brass lantern is 0.08 × 0.08 × 0.16 m, on a felt-padded harness.
- **Doors:** 0.90–1.00 × 2.00–2.10 m; none under 1.90 m that a person walks through.
- **Storeys:** ground floor 2.4–2.8 m, upper floors 2.8–3.2 m.
- **Sills:** 0.85–0.95 m; sedir windows 0.35–0.45 m.
- **Walls:** rubble stone 0.50–0.70 m, tuff 0.40–0.80, mudbrick 0.40–0.60, timber frame 0.15–0.20, Japanese walls 0.10–0.15, Norwegian plank 0.15–0.20.
- **Enlargement for readability:** at most 10 %. Any feature a puzzle reads must be at least 20 px at 1080p; hero dials at least 0.50 m, apertures at least 0.20 m.

== THE SEVEN PALETTE SCRIPTS (surfaces; every swatch inside the ceiling) ==
- **P Saatli 05:17** (İznik tile, shop signs): #D6D0C3 lime wash · #5E5B55 cobble · #7B766C grey timber · #94705F roof tile · #6C7563 sage shutter · accent #3D6680 İznik tile. Sky #182033 → #4A4A62; sky key #8FA3C8; shadow #20283A.
- **I Kapadokya 06:05** (carved tuff, weaving): #C8B3A3 · #8A7A72 · #4C4744 · #958865 · #6B5646 · accents #A77A6F faded madder kilim and #44506A kilim indigo. Sun #FFB27A; shadow #6C6F98.
- **IV Nil 12:00** (painted reliefs, reed): #D4CBB9 · #C9B293 · #998268 · #5D6248 · #A39A6E · accents #4E7480 faded Egyptian blue and #A3654A faded red ochre. Sun #FFF3E2; shadow #5D6F8E.
- **IX Prag 20:00** (sgraffito, iron, gaslight): #CDC6B6 · #5B5853 · #6C635A · #3B3A39 · #8A6254 · accent #6E8A80 verdigris; gilt #B39858 on the Orloj only. Gaslight #FFB066; shadow #1A2242.
- **X Japonya 22:00** (lacquer, paper, snow): #E1E4E6 · #D9D1BE · #5A4A3F · #8A7A60 · #888680 · #25231F · accent #A86048 aged lacquer. Moon #B4C2DA; paper windows #FFD39A.
- **XII Kuzey 00:00** (tarred wood, brass, aurora): #39332F · #8A8379 · #8C6052 · #585B5B · #D5D9DA · #9A8F78; brass #A6894F. Aurora #5FD8A0 / #8D78D4 in the sky only.
- **F Saatli, by day**: #DCD6C9 · #6A665F · #8C8A7C · #6A7050 · #9C7663 · accents #3D6680 tile and #B49A62 festival brass.

**Lale's own colours:**
- Coat: charcoal-brown wool #3B3631 (L 0.34). In IV she wears an indigo linen jacket #3E4A5C instead.
- Shirt collar and cuffs: #D3CBBB. Bag: canvas #8C8371 with leather #5A4434. Astrolabe: brass #B39858.
- Scarf: #922B2F.

Why she reads in all seven: value first. By day she is a dark vertical with a light collar and light hands against mid-to-light surroundings. By night she must have ΔL ≥ 0.12 from her background or a rim light. The scarf is far darker than the vermilion and rose bands, so it is never mistaken for hour-light, and every other red in the game is kept faded or light.

== CAMERA NUMBERS ==
- **Default view:** 21 m from the play plane, 2.6 m high, look height 1.9 m, look-ahead 1.6 m, vertical FOV 24.7° (a 32 mm lens on Super 35, 16:9). The path sits at 28–32 % of frame height, distant horizons at 55–62 %.
- **What that shows:** about 16.3 × 9.2 m at the play plane, about 117 px per metre at 1080p, Lale at 18 % of frame height.
- **Zone distances** written for the old 16 m default scale by 1.3. The I3 field zone becomes at least 24 m.
- **Depth of field:** physically based, 64 mm sensor, f/1.4, focused on the play plane. Thin-lens estimate of blur at 1920 px width:

  | Layer | Blur |
  |---|---|
  | play plane | ≤ 0.5 px |
  | near layer (z ≤ 8) | ≤ 1.9 px |
  | mid layer | 1.9–5.1 px |
  | far layer | 5.1–6.7 px |
  | old fore layer (z −7) | 3.4 px |
  | framing pieces 4–9 m from the lens | 9–29 px |

  The old probe setting (300 mm sensor at f/2.8, 16 m) blurred the near layer 4–7 px and the horizon 21 px. That is the miniature look, and it is retired.
- **Framing pieces:** at the edges only, at most 12 % of the frame, dark.
- **Letterbox:** 2.39:1 (bars of 12.8 % top and bottom) for set pieces, shiver moments and posters.
- **Movement:** no shake, no zoom punches; pushes at most 0.3 m/s; "on twos" retired.

== THE HOUR-LIGHT TREATMENT ==
- **By night:**
  - The flame stays candle-warm (core #FFE2B0, 30–60 nits).
  - The glass carries the band colour (8–16 nits).
  - The pool light is 70 % band over candle warm, with radius reach × 1.5 and a falloff that fades to nothing. At most three pool lights cast shadows per camera zone.
  - Motes are real dust: soft specks 1.5–3 cm. A settled pool shows 30–60, a walking pool 8–15. Each twinkles slowly as it turns (1–3 s), drifts the band's way, is brightest where something answers, and is brighter between camera and flame.
  - Things inside the pool are re-lit honestly, never re-graded.
- **By day:**
  - The pool light is invisible; the state changes carry the puzzle.
  - Motes grow to 8–10 cm and reach a scene value of 8–10.
  - The glass reads as tinted glass.
  - The optional ground glow ends at 0.7 × reach.
- **Bands against the palettes:** one row per chapter (§9.1). In P, the honey band is the complement of the blue night, and the quiet lavender pool sits close to the ambient, which is truthful. In X, keep vermilion lamps at least 3 m from the lacquer in frame. In XII, blue reads by brightness and by the fog clearing. In F, no two neighbouring hues touch in the poster.
- **Never:** a globe, dome or sphere; a ring or wall at the reach; a hard edge; darkening; a grade, LUT or fog colour inside a circle; a volumetric halo larger than 0.4 × reach; sparkles, stars, trails or sigils; synchronised or pulsing motes; fog cleared in a circle (XII's fog banks stay meshes).

== OTHER CONTENT IN ART_DIRECTION.md ==
- The traps table: toy, twee, stylised game asset, desaturated-and-dull, grimdark, photo-scan collage, miniature/tilt-shift.
- A material library of 18 materials with base colour, chroma, roughness and wear, plus a hand-polish rule.
- Exposure targets (night: frame mean L 0.18–0.26, darkest 5 % ≥ 0.06, moonlit wall 0.22–0.32) and atmosphere per chapter.
- Rules for people, animation and Lokum.
- The interface: brass astrolabe drawing, a notebook page with hand-lettered images instead of a font, prompts, and one serif (EB Garamond as the candidate).
- Prompting guide for Tripo: a "never in a prompt" list, words that pull toward our look, words to avoid, the negative prompt, and the technical settings.
- Ten key frames: KF1 is Saatli 05:17, the lantern over the workshop door; the others are the doorstep, the second tea glass, the Kapadokya island, the Nil farmer, the Street of Four Hours, the moon in the round window, the blue lane, six hours at once, and the first sunrise.
- Per-asset and per-scene checklists.
- Neighbours to stay clear of, added to the brief's list: Old Man's Journey, Gris/Journey/Alto, Inside/Limbo/Little Nightmares, Spiritfarer, Kentucky Route Zero, Tanpınar's Saatleri Ayarlama Enstitüsü, Tarkovsky's Nostalghia (a candle carried across a pool), Wild Strawberries (handless clocks), Hugo, Kiki's Delivery Service.

== EXACT TECH_SPEC CHANGES ==
- **§6.1:**
  - Added contract profiles: `cinematic` is the game's profile; `storybook` is kept only for the calibration set and the pipeline proofs; skins are allowed only under a future `character` profile.
  - 1–4 materials (storybook 1–3). The only extension is KHR_materials_emissive_strength. No meshopt or quantization in delivered files.
  - Cinematic textures: base colour, normal map, and ORM (one image shared by occlusion and metallic-roughness), all ≤ 2048². Sizes by use: 2048 for hero props, buildings, landforms, trees and Lokum; 1024 for medium props; 512–1024 for small props; 512 for tufts and far silhouettes.
  - A budget table for both profiles. Cinematic: hero 150k, building 200k, landform 200k, tree 70k, creature 40k, medium 40k, shrub 30k, small 12k, tuft 1.2k, far silhouette 8k. File size 4 MB guide, 16 MB hard cap. A provisional scene total of ≤ 6 M triangles per camera zone, to be measured.
  - The production bullet now names `cozykit.ingest`.
- **§6.2**, retitled "Characters and puppets":
  - People and animals are skinned meshes (≤ 4 influences per vertex), bound in the rig's rest pose, no animations in the file. Provisional `character` profile at 60k triangles for a hero, 30k for townsfolk and animals.
  - Rig joint names equal the skeleton's bone names. The core emits per-joint transforms (`emit_joints`).
  - Rigid puppets remain for mechanisms and as a fallback.
  - "On twos" is off by default.
  - The bone-setting engine API must be verified in UE_API_FACTS before the shell uses it; until then, fall back to rigid parts or a placeholder.
- **§7:** one bullet changed from "windows/embers 4–25 nits" to: windows 3–12, embers 4–15, hour glass 8–16, flame cores 30–60, with a dated note saying why.
- **§8:** the camera numbers above, the DOF numbers above, the retirement of the miniature, a no-DOF star layer, and the letterbox.
- **§9.6:** a dated bullet "2026-11-27 — the cinematic direction" listing these four decisions.

== WHAT I AM UNSURE ABOUT / WHAT NEEDS SOMEONE ELSE ==
1. **Camera distance.** Moving from 16 to 21 m keeps the adult Lale at 18 %, but every on-screen cue shrinks to 76 %. MECHANIC §4 says the cues must be readable at 16 m, so the S0 readability frames must be shot at the new camera. If cues fail there, the fallback is 16 m with Lale at 24 % of frame height.
2. **Lale's height** (1.66 m) is my assumption pending the writer's CHARACTERS.md. The camera distance scales with it.
3. **MECHANIC R4.2.** Lale's shade box is 0.45 × 1.25 m, sized for the old child. For an adult it should be about 1.6 m tall. I did not touch the rule; it only affects the `lale_shade` toys, such as the X snow cat.
4. **Speeds.** Lokum at about 0.6 m/s is several times a real tortoise's pace, and Lale's 2.4 m/s is a fast stride for an adult. I wrote animation guidance that forbids foot sliding and recommends about 1.7 m/s for Lale. These are design numbers I did not change.
5. **Depth of field is a thin-lens estimate.** How Unreal maps sensor width, f-stop and FOV is unverified. The probe sent a 300 mm sensor although the core default is 64 mm; someone needs to check what the shell actually sets.
6. **Skinned characters are not built anywhere yet:** the engine bone API, Epic's import of skinned GLBs, and the cozykit `character` profile. For the engine version of the look frame I prescribed posed static meshes.
7. **Tripo set 2 has not been approved** (credit block, see tripo_test2/REPORT.md). The look frame also needs a generation that is not in the set 2 list: the neighbour, an older woman seated at a window.
8. **Fiction re-dressings I made** (no rules touched):
   - The brass paw mark becomes an engraved brass disc set in the paving.
   - The workshop is the ground floor of the neighbour's house, with a sedir window so her anchor (y 2.9) fits.
   - The akşam sefası are a cream-white variety, because real magenta ones break the ceiling.
   - The pre-dawn moon is a waning crescent in the east, instead of the old doc's moon high on the left.
   - The tower position (x 101–104.2, z 8–11.2, face at 13 m) is my choice.
   - A black-bordered death notice (vefat ilanı) on the workshop door, with no legible name.
9. **Unrendered targets.** The frame-brightness targets, the scene triangle total and the sky-light tuning advice have not been tried on any render. EB Garamond's Turkish coverage was not verified here.
10. **Interface items to retire** (they still appear in the r4 captures): the childish handwriting font, the rounded panels and the digital dial overlay. The UI owners must remove them.
11. **Old colour scripts.** The colour scripts in docs/chapters/*.md are superseded by ART_DIRECTION §4.3; the writer should replace them when rewriting those documents.