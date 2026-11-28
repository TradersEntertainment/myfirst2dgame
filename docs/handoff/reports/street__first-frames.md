# Sokak: ilk kareler / The street: first frames (2026-11-28)

## Sahibe özet (Türkçe)

1. **Baktığın şey:** Tripo'nun ürettiği parçalardan kurulmuş tek bir sokak, iki ışıkta: gurup (8 Ekim 2004, 18:49) ve varış (şafaktan önce, 05:17). İkinci turun kareleri: `previews/street/sokak_gurup.jpg`, `previews/street/sokak_varis.jpg`, önce/sonra karşılaştırması `previews/street/once_sonra.jpg`.
2. **Yabancılar ne dedi:** Projeyi hiç bilmeyen altı kişi baktı. Gurup 7/7/7, varış 6/6/5 aldı (sanat yönetmeni ilk kareye 5 ve 3,5 vermişti). Üçü de gurubu "dusk, just after sunset" (gün batımının hemen sonrası) diye okudu. Altısının da gözü ilk önce mavi kapının yanındaki fenere gitti, hedeflediğimiz de buydu.
3. **Yer ve kitle:** Altısı da "Mediterranean" dedi ve altısı da Türkiye'yi andı. Ama hiçbiri ilk tahmin olarak söylemedi: ilk tahmin hep Yunanistan ("most likely Greek", "Pelion"). Verilen her on yıl aralığı 2004'ü kapsıyor. Altısına göre de oyun "teenagers and adults" için.
4. **Hâlâ zayıf olanlar:** Varışın saati okunmadı. Kimse kesin olarak "şafaktan önce" demedi, üçü de "late dusk" dedi (yalnızca biri "or near dawn" diye ekledi). Altısı da sağdaki bakkalı "very dark / black mass", arka kasabayı "pasted / cutout", kaldırımı "tiled texture" diye tarif etti ve sokağı boş buldu ("no people"). İkisi "diorama", üçü "asset" kelimesini kullandı. "Low-poly", oyuncak, yapay zekâ ya da plastik diyen olmadı.
5. **Hikâye uyarısı:** Varışta sokak lambası bilerek sönük (iki akşamdır kimse yakmadı). Ama iki kişi bunu "a light someone forgot to place" (unutulmuş bir ışık) diye okudu. Bu kararın görüntünün içinde bir ipucuyla anlatılması gerekiyor. Bir izleyici de gurup için "cozy" dedi.
6. **Sırada ne var:** Varışta sağ ufuktaki şafak aydınlığını büyütüp ısıtmak ve sağdaki üçte biri ay ışığıyla açmak. Gurupta ön sokağı yeniden yapmak: ıslak taşlar her ışığı yansıtacak. Ayrıca Türkiye'yi gösteren işaretler eklenmeli. PC'ye 4K brifi gidiyor (`docs/handoff/briefs/street_pc_finals.md`), ikinci Tripo turu için de dokuz parça öneriliyor.

---

## The artist's two reports (short)

**Report 1 (first finals; from `pipeline/previz/street/PROGRESS.md`, no separate text was passed to the recorder).**
- 36 pieces were decoded (24 kit pieces and 12 earlier ones) and normalised into `pipeline/previz/street/`. The true sky comes from `pipeline/sky` (gurup 2004-10-08 18:35, varis 2004-10-07 05:17).
- 15 dusk passes and 4 arrival passes were worked through the director's lists of 10:42 and 11:15.
- Finals at 1920 x 1080, 128 spp: gurup 520 s, varis 205 s.
- Judge results:
  - gurup: dead tenths 1 FAIL, rest 0.066 FAIL, detail 0.726 FAIL.
  - varis: mean L 0.322 FAIL, rest 0.014 FAIL, detail 0.836 FAIL.
- Open items it named: no quiet areas, varis too bright, a voronoi terrace wall, grainy smoke, and weak kit pieces (the awning on poles, the sign and bell bracket, the shutter pair, the plane tree).

**Report 2 (second finals, round 2).**
- All ten of the art director's notes were applied.
  - Dusk is the true 18:49, with the sun 1.9 deg under the horizon. A linked pink rim light falls on the tower only. The sky is painted amber-rose low on the left (138) and violet on the right (97). Exposure is down 1.3 stops.
  - Far rows right of centre are deleted, and the far town is hazed by depth.
  - The lane is darkened, leaves are cut from 920 to 270 and gathered, and there is a wet strip with a painted reflection (a flat puddle cannot mirror a 2.4 m lantern from a 2 m eye).
  - The olive is pushed back, the awning has no poles and is tilted out, and the shop is lit by a green-white tube.
  - The lamp post is left of the stair mouth, and the terrace is plaster over a dark plinth.
  - The lights are ranked: lantern 186 > bakery 95 > lamp 60 > tea-house 48 > shop 45 > TV 18.
  - Varis exposure went from 36 to 18. The moon is at 38 deg (an art decision). The paleness sits low on the right, and stars are upper left only.
  - The smoke is now a painted plume. Surfaces were toned down (normal 0.3, roughness ≥ 0.8). The left gap is closed with the tea-house, the gate and the arbor, and two cables and a dish were added.
- Code fixes: `tools/package.json`, render now decodes and normalises by itself, `pieces.json` is written with LF, stars and grain are scaled by width, Node is listed in the PC brief, and there is a new `interactive.json`.
- Finals: gurup 554 s, varis 171 s. The first finals are kept as `passes/final1_*.jpg`.
- Judge:
  - gurup: dead 0 PASS, rest 0.132 FAIL, detail 0.558 FAIL.
  - varis: mean L 0.257 PASS, rest 0.089 FAIL, detail 0.645 FAIL.
- The artist's own weak spots:
  - The tower foot is cut by the haze, and the near puddle reads as a glowing bar.
  - The tea-house is mostly off-frame, the bougainvillea barely shows, and the cat is tiny.
  - The varis far town is a soft blue-grey ghost band, and the grocer's ground floor is nearly black.
- Next step it proposed: one simplifying pass on the front row. A big shadow from the left should swallow the grocer and the tea-house, leaving only his house, the stair and the bakery in light.

## The art director's notes (on the FIRST finals, short)

- Scores: gurup 5, varis 3.5. Verdict: "the pieces themselves are good"; each frame is "one lighting decision and one simplification pass away".
  - Gurup read as 16:30 golden light on a diorama.
  - Varis read as day-for-night, with a black right third.
- The ten fixes:
  1. Make the dusk a dusk.
  2. A value plan: sky / hazed town / front row / dark street.
  3. The bottom band: one wet gutter line, fewer leaves, the cat on the doorstep.
  4. The right third: olive scale, awning, the grocer's fluorescent.
  5. The centre: lamp post, stair, voronoi wall, pier.
  6. Rank the lights; windows as rooms; the TV as a dim blue.
  7. Varis exposure, silver against deep shadow, paleness on the RIGHT.
  8. Remove the smoke volume.
  9. Less plasticky surfaces.
  10. The left gap, the garden gate, 2004 cables and a dish.
- Keep:
  - the cumba house, its lantern and the 5:17 clock;
  - the bakery room;
  - the tower and the cypress;
  - the solar heaters, moped and chairs;
  - the dark lamp post in varis;
  - the true sun and moon;
  - the low ground line in the 16:9 frame.
- Code: npm install for the decoder, render dying on a missing cache, CRLF in `pieces.json`, stars and grain sized in pixels, the EXR docstring, Node not listed. The artist reports all of these done.

## Tallies (full text and every quote in `previews/street/BLIND_STREET.md`)

| | gurup (dusk) | varis (before dawn) |
|---|---|---|
| Hour read as intended | **3 / 3** ("dusk, just after sunset", all three) | **0 / 3** firmly; 1 / 3 hedged ("could be late dusk or near dawn"); 3 / 3 say "late dusk" |
| Season | autumn / late summer, 3 / 3 | autumn, 3 / 3 |
| Place, first guess | Greek 3 / 3 (V3: "Greek or western Turkish (Anatolian)") | Greece 3 / 3 ("most likely Greece") |
| Turkey named at all | 3 / 3 ("possibly western Turkey") | 3 / 3 ("Turkey's Aegean coast", "Balkans or Turkey", "possibly Turkey or Italy") |
| Decade contains 2004 | 3 / 3 (1990s-2000s, 1980s-2000s, 1990s-2010s) | 3 / 3 (1990s-2010s, 2000s-2020s, 1990s-2010s) |
| Audience adults / teens+ | 3 / 3 (V2 "works for everyone" but "aimed at teenagers and adults") | 3 / 3 |
| Eye goes first to the lantern | 3 / 3 | 3 / 3 |
| low-poly / toy / AI / plastic / copy-paste | 0 | 0 |
| diorama | 0 | 2 ("reads a bit like a diorama"; "diorama-style 3D render") |
| asset | 1 ("kit-bashed assets") | 2 ("photo-sculpted assets"; "asset-kit pieces dropped in") |
| "pasted" | 2 | 3 |
| Right building too dark | 3 / 3 | 3 / 3 |
| Background town flat / cutout | 3 / 3 | 3 / 3 |
| Cobbles / puddles tiled, pasted | 3 / 3 | 3 / 3 |
| No people | 3 / 3 | 3 / 3 |
| Scores | 7, 7, 7 (mean 7.0) | 6, 6, 5 (mean 5.7) |
| The one change | foreground street with wet reflections of every light (V1, V3); life and motion (V2) | lighting (3 / 3): "turn on the street lamp" (V2, V3), moonlight fill and haze (V1, V2) |

Flags:
- Gurup V2 said "cozy", which the brief rules out.
- Varis V2 and V3 read the story-dark lamp post as an error: "a missed opportunity" and "a light someone forgot to place".

## The PC brief to send

`docs/handoff/briefs/street_pc_finals.md`, written by the artist and ready to send as it stands. It asks for:
- the same two frames at 3840 x 2160, 512 spp, on the RTX 3090;
- a side-by-side check against the 1920 frames;
- the six-second clip;
- verification of `pipeline/previz/street/interactive.json`.

It covers setup (Node, the decoder's npm packages) and says to change neither `render.py` nor `post.py`.

Recorder's caution: the brief freezes the round 2 look as "approved". The blind round says the varis hour does not read yet. Rendering varis in 4K now would freeze a frame that fails its main job. Send the gurup half now, and hold the varis 4K until the dawn read is fixed, or accept that it will be re-rendered.

## Pieces proposed for a second kit round

From the artist, regenerate:
1. An awning without ground poles, with separate arms. Its pivots are guesses because it is one welded piece.
2. A shop sign and a bell bracket, with the wall plate facing the camera and the board and bell as separate pieces.
3. A single shutter leaf. The kit's pair is one file, squashed for "open".
4. A cat with a separate tail, so the clip can move it.
5. A plane tree with real foliage. The test version is orange clumps.

From the artist, add:

6. A far-town silhouette block made to sit low and wide behind roofs, plus a western ridge. This answers the 6 / 6 "flat cutout background".
7. A whitewashed neighbour façade for the right third with one simple lit window. This answers the 6 / 6 "right building too dark"; the grocer is the weak 1:1 area.
8. A garden gate with the bougainvillea toward the camera.
9. A doorstep or threshold piece, because the cat and the leaves have nothing to sit against.

The recorder adds, from the blind round (for the director to decide; none of these were asked for by the artist):
- Something that says Turkey and not Greece. 0 / 6 viewers made Turkey their first guess, and the bell tower, Pelion stone and solar heaters all pulled toward Greece. Candidates:
  - a small mosque dome or minaret among the far roofs;
  - a çeşme with an Ottoman inscription plate;
  - a Turkish-pattern shop sign without readable text;
  - a tea-garden detail (tulip glasses large enough to read).
- A larger, clearer cat silhouette, or a seated figure seen through a window. The street was empty to 6 / 6, and 0 / 6 were sure the cat was a cat.
