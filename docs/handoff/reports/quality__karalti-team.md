# Karaltı ekibi — 1. aşama kapanış raporu (2. düzeltme, 28 Kasım 2026 gecesi)

**Özet (TR):**
1. İnceleme bulgularının 14'ünden 11'i düzeltildi ve yeniden ölçüldü, 2'si kısmen düzeltildi. 1'i yapılamadı: kör test. Bu oturumda da yeni izleyici başlatma aracı yok. Sayfalar, sorular ve cevap anahtarı hazır; yönetmen çalıştıracak.
2. Bedenler artık Lale iskeletinin adlarıyla kurulmuş bir iskelete bağlı ve onunla pozlanıyor. Canlı kişi ve karaltısı aynı örgü ve aynı kemik; boy değişimi 0,0 m olarak ölçüldü. Etekten ayak çıkmıyor (geometrik denetim + göz).
3. "Maymun" genişliği 1,96 kattan 1,23 kata indi (hedef 1,2: hâlâ kalıyor). Rahmi'nin takke kenarı ve boynu profilde okunuyor. Cevdet'in yumruğu yüzünün bir kol boyu önünde ve bir kapıya dönük.
4. İki ses taslağı yapıldı (`previews/audio/karalti/`). Eşleştirme testi için iki karaltı daha (Hilmi, Meliha), bir "delik" merdiveni ve bir delik denetim figürü hazır. Değer üst sınırı artık kör testten gelecek.
5. 1. aşamanın kapısı **geçilmedi**: kör test yok, kadife kenarı 05:17'de az farkla kalıyor, KF1'in gerçek sokağında ölçüm yok. 3/4 görünüşte "cüppeli keşiş" riski azaldı ama bitmedi. Bu gece PC'ye gönderilecek dosya yok.

## What exists and where

- **Design document:** `docs/design/character/KARALTI.md`, revision 2. The table of risk readings in §1 now also covers wraith / reaper / dementor, the generic shadow creature, ape / golem, and "statue on a pedestal". §3 covers the 1.2 cm neck, the coat step, the bell rule and tufts. §4 covers:
  - the value contract against a wall ring;
  - the upper bound withdrawn and handed to the blind ladder;
  - the hole control;
  - the UE5 lighting-channel risk and its two fallbacks.

  §6.1 and §6.2 have the revision-3 poses, §6.3 is fixed, §6.4 covers households 6 and 9 as proxies, and §7 records that the sketches were made.
- **Owner's half page:** `docs/design/character/KARALTI_TR.md`, rewritten.
- **Look-dev tool:** `pipeline/_explore/karalti/lookdev.py` and its README. It now provides:
  - the rigged proxies `Person`, bound in an A-pose and posed by an armature with Lale names;
  - IK arms;
  - a shell cut in pose space;
  - a bell sized from the shell;
  - tuft cards;
  - a wall-ring meter, an edge meter, a width ratio and a geometric no-feet check;
  - the `delik` control;
  - a `checks` block in every .json;
  - `--shot lineup|rig`.
- **Rig file:** `pipeline/_explore/karalti/rig/proxy_rig.json`. It holds:
  - the four persons' bones under Lale names;
  - the cloth settings;
  - the hem and forearm spring chains in Lale's `springs` format;
  - the bind and no-feet check results.
- **Blind sheets:** `pipeline/_explore/karalti/sheets.py` builds `previews/character/karalti/sheets/`:
  - `sheet_01`, `sheet_02`, `sheet_03`: pairs, Rahmi alone, Cevdet at a door;
  - `sheet_04a` and `sheet_04b`: B16, 1 of 4;
  - `sheet_05`: the hole ladder, body L 0.02–0.18, shuffled;
  - `sheets_key.json`: the answers, never to be shown to viewers.
- **Judged frames:** all at 1.5×, 24 samples, game camera. Each has `_1x`, mask and `.json`, and I opened and looked at each one.
  - `previews/character/karalti/p1_malzemeler_2000.png` and `p1_malzemeler_0517.png`: the living man and A, B, C plus the hole control, all at yaw −55, with C's lantern behind it.
  - `p1_ciftler_2000.png`: Rahmi in profile, and Cevdet's karaltı at a shop door.
  - `p1_dizi_siluet_mask(_1x).png`: four karaltılar and four living people, side view, masks only.
- **Results:** `previews/character/karalti/LOOKDEV_P1.md`, revision 2. It holds the numbers, what I saw, the blind protocol, and what is still owed.
- **Sound sketches:**
  - Timelines: `pipeline/audio/karalti/karalti_rahmi.json` and `karalti_cevdet.json`.
  - Outputs, built with the project's `pipeline/audio/sketch.py`: `previews/audio/karalti/karalti_{rahmi,cevdet}_ses.mp4`, `.wav`, `_loudness.png` and `.json`, plus the 16:9 frames `kare_*_169.png`.
  - Loudness, measured: Rahmi −24.1 LUFS, true peak −1.5 dBTP. Cevdet −24.0 LUFS, true peak −5.7 dBTP.

## Phase 1 "done means": item by item

| Item | State | How checked |
|---|---|---|
| Five blind viewers: person word, no monster word | **not measured** | no Agent tool in this session (ToolSearch shows none); protocol and sheets are ready |
| ≥ 3/5 sadness / longing / unease | **not measured** | same |
| B16 match ≥ 4/5 | **not measured**, but now buildable | four karaltılar exist; sheets 04a/04b; key in `sheets_key.json` |
| Body ≥ 0.04 L below its local background | **holds** on the test wall | `checks` in the .json files: kadife ΔL wall 0.198 at 20:00 and 0.166 at 05:17; tasvir 0.207 / 0.175; Cevdet at the door 0.099; the floor pools are excluded from the ring. **Not measured in KF1's street.** The brief's judge-kit `frame` meter was not used (my own ring meter). |
| Director signs one material and the pull method | **open** | decisions asked below |

Other checks I ran, with their outputs read:
- **No feet:** for all four persons, 0 shell vertices lie outside the bell.
- **Rig:** Blender skin against our own linear-blend skinning, error ≤ 0.056 mm; bone length change 0.0 m.
- **Hole control:** fails the hole check (p05 0.000).
- **Kadife edge:** passes at 20:00 (0.051), **fails at 05:17 (0.046)**.
- **Width ratio:** fails (1.23–1.25 against 1.2).
- **Lantern:** C 0.110.
- **Samples:** the .json files record 24.

## Findings: one line each

1. **No blind round (breaks): not fixable here, made ready.** This session has no Agent tool either. The director runs it. Households 6 and 9 were built, so B16 can now be built (sheets 04a and 04b). Reaper, wraith, dementor, monk and ape are on the fail list.
2. **No sound sketches (breaks): fixed.** Two sketches were rendered and measured from catalogue sources and synth (Rahmi: latch, hinge without slam, kneading with one beat in four missing, flour breath, over the hush; Cevdet: two ratchet clicks, an unfinished tap-sum, paper). Correction to the evidence: `sfx_cmn_brush_paper` is **retired** in the manifest, so the paper is synthesised. Nobody has listened yet.
3. **Feet show through C's hem (breaks): fixed and checked.** I could not reproduce the two balls in close-up renders of the old geometry; there was no foot geometry in the scene. The likely cause was fold lobes in the bell at the pool. The bell was rebuilt: fold depth falls off toward the pool, the top is sized from the shell, and the shell is cut 3 cm inside the bell in pose space. A geometric no-feet check is now in every .json and passes. A 1.5× crop of A's and C's hems shows no lumps.
4. **Ape / golem read and width (wrong): partly fixed.**
   - Living and karaltı were already at the same yaw (−55) in the materials frame. The pairs frame now holds Rahmi in profile, again at the same yaw.
   - Hands are together and close to the belly (IK); the waist bend went from 28° to 18°; the knees are straight.
   - Width ratio went from 1.96 to 1.23 in three-quarter view and 1.23 in profile. Still above 1.2; the check was not weakened.
5. **Rahmi's head reads as a hood (wrong): fixed by eye in profile.** The neck offset went from 3 cm to 1.2 cm, and a 2 cm brim step was added; both are visible in the pairs frame and the lineup. The reviewer asked for a check at 190 px and at 40 px from the mask: the 40 px check is unverified until the blind B16 round.
6. **Cevdet as dementor or ringwraith; the knock does not read (wrong): fixed by eye, new fault found.**
   - The bell starts at mid-shin, with the coat step at the knee, ears and the glasses' ridge; the neck is tight.
   - The fist sits about 26 cm ahead of the face at head height, at a drawn shop door, with the head bowed.
   - New fault: seen from behind in three-quarter view he looks plump, and the step reads as knee breeches. The next pass stands him in profile.
   - The Ico-style shadow-creature risk now has its own counter-rule in §1.
7. **§6.3 contradicts §6.1 (wrong): fixed.** §6.3 now says "hands together low, below the belly", and Cevdet's, Hilmi's and Meliha's lines were added.
8. **The upper bound was moved to fit the result; ring on the test wall (weak): partly fixed.**
   - The ring now excludes the floor pools (ΔL wall).
   - The 0.28 bound is withdrawn; it is kept only as a provisional flag.
   - The bound will come from the blind hole ladder (sheet 05).
   - A planted L 0.008 control fails the hole check.
   - **Not done:** a measurement in the real KF1 street. The KF1 build cannot take proxy figures without editing files outside my brief, and no 20:00 street exists.
   - I used my own ring meter, not the judge kit's `frame` meter.
9. **Kadife is flat (weak): fixed at 20:00, 0.004 short at 05:17.** A velvet albedo ramp was added, and the .json now carries `edge_minus_core_L`: 0.051 at 20:00, 0.046 at 05:17. The body's p05–p95 spread rose from 0.04 to 0.10.
10. **No fibres visible (weak): partly fixed.** A 1 mm fibre is a tenth of a pixel at the game camera, so the fibres became 1.2 cm tufts (cards). They show as a ragged fringe in the silhouettes and hardly at all in the lit frames. The meter for this is crude.
11. **Lighting channels vs Lumen (weak): written.** It is now a phase-3 `requires` question, with two fallbacks in KARALTI.md §4: a core-fed `fire_reject` clamp on indirect light, or an unlit body that keeps only the core-fed edge.
12. **The lantern reads as a wall socket (polish): fixed.** The glass is now tinted, at low emission, with an iron cap and tray; the lantern measures C 0.110 (L 0.315). In the materials frames, C's lantern hangs behind the figure.
13. **samples = 1 in the .json (polish): fixed.** The beauty pass's count is stored before the mask pass; the .json files say 24.
14. **No skinned shell, skeleton or spring chains (weak): mostly fixed.** Each proxy is now a rigged person: a skeleton with Lale names, the mesh skinned to it, and the shell skinned with the body's own weights. The spring chains are named and parented with numbers in `proxy_rig.json` but **not solved** (phase 2). It is still a proxy body, not a real heavy-man model.

**Kept from "must not be lost":**
- the three-part pull, with the head turned toward what the person will not look at;
- the record of the failed hypothesis and of every wrong reading turned into a rule (wraith, statue, plump added);
- Cevdet's bowed head with the raised hand;
- the swell kept in the cloth;
- the two document conflicts left to the director;
- the birdcage cover;
- the neutral sheets and the protocol, now six questions.

## Unverified

- Every blind criterion: B15, B16, the hole bound, the R18.4 word test.
- How the sound sketches sound to a listener.
- The value contract in KF1's real street, and any 20:00 street.
- Whether 05:17 and 20:00 truly differ: the honey street lamp still dominates both.
- The 40 px signatures.
- The width target of 1.2.
- Cevdet's plump and breeches read.
- The new "robed monk" risk in three-quarter view, with the bell from mid-thigh.
- Rahmi at his roof station over the skylight: not rendered.
- The engine questions: lighting channels against Lumen; the shell and the springs.
- My reading of the pictures is my own eye; assume I am optimistic.

## Decisions asked of the director (unchanged, plus one)

1. Sign A kadife, with C's backlit edge as the `edge` response, subject to the blind round.
2. Sign the three-part pull method, with the weightless counterweight.
3. Sign "evening fire does not land on its body", together with its engine risk and its fallbacks.
4. Rule on R18.3 (swell) against A11.8 (no growth): my proposal is that the cloth swells and the body never does.
5. Rule on R18.4 *canavar* against B15: which word list scores the still look.
6. **New:** run the blind round in `LOOKDEV_P1.md` §Blind (five Explore viewers, six sheets), and set the upper value bound from the hole ladder.

## Next phase of this package

Phase 1 closes after:
- the blind round;
- the director's signature;
- three short look-dev steps, about one render each:
  - Cevdet in profile to his door;
  - Rahmi at his roof station;
  - the kadife edge at 05:17.

Phase 2, motion (about one night of work, not started), covers:
- the core solving the hem chains;
- the "stopped clock" strip against a smooth strip;
- the telegraph, the lunge as a reach, the lift (the birdcage cover) and the wrong hour;
- sound synced to the strips.

## PC-round brief files to send

**None tonight.** Phase 3's brief, `docs/handoff/briefs/karalti_pc_round.md`, is written only after the director signs phase 2. It must carry the lighting-channel against Lumen `requires` question from KARALTI.md §4. The blind round needs no PC: it is run from the director's session with the Agent tool.
