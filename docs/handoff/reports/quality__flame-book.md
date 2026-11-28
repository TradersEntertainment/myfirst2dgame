# flame-book (Q02) · kapanış raporu · 28 Kasım 2026 sabahı

## Özet (Türkçe)
1. Eleştirmenin 15 bulgusundan 12'si düzeltildi ve yeniden ölçüldü: mumun mumu artık alevden parlak değil, sırığın camı küre değil, fırın tek bir ateş, yakın plan alevleri 90–134 px, duman kareleri görünüyor; on şeridin hepsi 30 kare/s'de yeniden çizildi ve hiçbiri kendi ölçerimde kesme değil (en büyük tek adım 0.11–0.48, eşik 0.5).
2. Kapanışta üç gizli hata bulundu ve düzeltildi: KF1 kopyasında KF1'in eski sert fener ışığı hiç silinmemişti (ışık iki kattı, "çıkartma" konileri bundandı), altı piksel sayfasındaki fırının ağzı hiç açılmamıştı, kibrit tek karede tam parlıyordu (kesme).
3. Bir bulgu kanıtla reddedildi: ekrandaki durgun titreme (%1.3) %2'ye çıkarılırsa alev %8 tavanını aşıyor; sözleşmenin sinyal olduğu kitaba yazıldı.
4. Kör tur hâlâ yapılmadı: bu oturumda yeni ajan açan araç yok. İki paket hazır (altı piksel ve yakın plan "ateş mi, parlayan şekil mi?"); yönetmen çalıştırmalı. Motorda hiçbir şey görülmedi.
5. Açık kalan en büyük risk: oyun kamerasında açık sırık alevi küçük sıcak bir top gibi parlıyor; Lokum'un feneri hâlâ mor bir kutu; ince mum ve kibrit altı pikselde soluk bir çubuk.

## What exists and where
- Book: `docs/design/FLAME_BOOK.md` (Turkish summary first; §3 now states which amplitude the contract means; §4 flare row; §6 wall rule at 2 × d_min; §7 rewritten with the close-out's measures; §8 items 9–11 added; §9 rewritten).
- Code, `pipeline/previz/flame/`: `flame_model.py` (flare attack 0.10 s; oven sheet kept off the card's sides, softer tongue threshold), `ST_FlameCard.ush` (oven branch re-ported to the current model; still uncompiled), `lookdev.py` (oven: front not lit by its own fire, sheets at separate depths, cutter moves with the front, 1.8 m interior; flare strip; six-pixel crop centres with perspective), `measure_strips.py` (shape from the card mask; meeting sums both cards; flash meter; flare), `kf1_flames.py` (removes KF1's flame lights by base name and prints them; 6 cm source for the lantern; Lokum panes 0.6 nits; pole 45 cm off the facade), `kf1_compose.py` (three-panel label), `test_flame_model.py` (unchanged; 8/8 pass).
- Pictures, `previews/fx/flame/`: `closeup_sheet.jpg` + `_measures.json`; `strips/{idle,kindle,meeting,gutter,snuff,cap,pinch,blowout,flare,refuse}/` (frames, mp4, strip/flicker/pop/flash reports, flameview, measures); `sixpx/sixpx_{night,day}_{a,b}.png` + keys; `blind/sheet_*.png` + `KEY_not_for_viewers.json`; `blind/round1/`, `blind/round2/`; `kf1/kf1_before_after.jpg`, `kf1/kf1_after_crop.jpg`, `kf1/kf1_game_camera_all_flames.jpg`.
- PC brief: `docs/handoff/briefs/flame_book_pc_finals.md` (one check line added).

## Done-means, item by item
- **FX-1 / FX-2 on my meters: met.** Idle signal in band (peak 0.77–1.35 Hz, in-band 1.2–2.4 %, excursions ±8 %): `python -m unittest test_flame_model`, 8/8 OK, run after the last change. Shape vs light (card-mask area against wall luminance) ≥ 0.8 on every lit strip: 0.88 (flare) to 1.00 (cap, pinch); idle 0.97; meeting 0.95 with both cards. Read from each `*_measures.json`.
- **FX-3: met on my meter.** Every state has a 30 fps strip; largest single-frame share of the whole change 0.11–0.48 for every lit strip (gutter 0.48 and flare 0.48 are near the 0.5 threshold, which is mine). Flash meter: 0 per second on all ten strips. Every strip's frame sheet was opened.
- **Blind round: not met.** 0 viewers. No Agent tool in this session.
- **The director signs one picture per type: not yet.** The sheet is delivered (`closeup_sheet.jpg`, row 1), unsigned.

## Findings, one line each
1. Blind round not run: **still open.** No tool here starts a fresh agent. Both packets were regenerated from the new pictures. Round 1 is in `/tmp/v7fff5e`, round 2 in `/tmp/q7m3k2`; run sheets are in `blind/round1/RUN.md` and `blind/round2/RUN.md`.
2. Pinch / cap cuts and "hiçbiri kesme değil": **fixed.** Both re-rendered at 30 fps: pinch over 0.18 s, cap over 0.22 s. Measured pinch 0.27 / 0.28 and cap 0.30 / 0.22. The Turkish summary now states the measured numbers. No exemption is asked.
3. Taper wax clipping white: **fixed.** The wax is excluded from its own light and glows by a small emission instead. Close-up cell: wax max (210, 155, 127), no pixel at white; flame 255. The meeting strip shows no white sticks.
4. Pole collar as a sphere: **fixed.** The collar is a short band below the cup and the lid folds back out of sight. No ball is visible in the pole, cap or running cells (opened).
5. KF1 discs / blue lamp electric: **partly fixed.**
   - The blue-band light is now tinted 30 % and reads warm-white.
   - I found that KF1's own hard 2 cm light was doubled under the flame light, and removed it.
   - The pole now stands 45 cm off the wall: the wall beside it went from 245 to 217 of 255.
   - **Rejected:** the remaining round pools are inverse-square pools of a bare flame, not a halo sphere.
   - **New risk:** the open pole flame blooms into a small ball.
6. Close-up flames under 80 px: **fixed.** Cells are 450 × 600, and each one prints its height from the card's own mask. The smallest type is 90 px (the oven); the others are 99–134 px.
7. Smoke cells black: **fixed.** Each has a rim light that lights only the smoke, and the cell says so. Max display is now 50 / 51 / 87 (was 31 / 28). The threads read at sheet size (opened).
8. Oven: **fixed.**
   - It is one fire of three overlapping sheets rooted in the embers. The book says so and no longer gives a count.
   - The neon arch is gone: the fire's light is excluded from the front.
   - A hard vertical edge (two coplanar cards) was found and fixed.
9. Light against light correlation: **fixed.** The meter now correlates the card mask's area and height with the wall's light, per strip; the values are listed above.
10. Idle flicker 0.8 % / 1.1 %: **contract clarified, increase rejected.**
    - The contract means the signal, and §3 now says so.
    - Displayed now: 1.3 % on the wall, 0.4 % on the clipped flame.
    - ≥ 2 % displayed needs about 3.5 % of signal, and the lantern already reaches 0.917–1.081, so the ±8 % ceiling would break.
11. Six-pixel sheets missing types: **fixed.** The lighter and the oven are added, and every type has at least one night and one day cell (counted from the key). Two bugs found on the way were fixed: the oven's mouth was never cut, and the crop centres ignored perspective.
12. Flash meter not run: **fixed.** Run on all ten strips; 0 flashes per second each.
13. KF1 before/after unchanged: **partly fixed.**
    - Cause found: the doubled KF1 light (item 5).
    - The cones are now softer (6 cm source), the pool comes from one light, and Lokum's panes are at 0.6 nits.
    - Lokum is still a box at sheet size, and nothing has been re-shown to blind viewers.
14. Oil lamp contradiction: **fixed.** §2 states the measured state (vanished at 30 cm; now 35 cm off; the blind round decides).
15. PC brief folders and blind sheets: **fixed.**
    - OUT is the return folder, and the `blind_sheets.py` line is added.
    - New: a check that each KF1 run removed `['lantern.001', 'lokum_candle']`.

## Unverified
- Any stranger's reading: both blind rounds have 0 viewers.
- The engine: nothing has been captured, `ST_FlameCard.ush` is not compiled, and sparks are not ported.
- The PC's GPU renders.
- The mp4s: I looked at every frame on the contact sheets, not at playback.
- Whether the gutter and flare (0.48) read as cuts to the eye at full size.
- Whether the round pools at game size read as "lamp" to strangers.

## Next phase
The brief has no phases. The next step, in order:
1. The director runs the two blind rounds (five fresh Explore agents each, with the verbatim prompts).
2. Fix whatever they call a bulb or a ball: the pole's bloom at game size, then Lokum's box, then the taper's stick.
3. Narrower-band idle noise.
4. The first engine capture of grandfather's lantern with `ST_FlameCard`.

## PC round
- **Send:** `docs/handoff/briefs/flame_book_pc_finals.md`.
- **Must come back:** in `docs/handoff/pc_runs/<date>/flame_book/`:
  - `closeup_sheet_hq.jpg` + `_measures.json`;
  - `sixpx/` (four PNGs + keys);
  - `blind/sheet_{night,day}_{a,b}.png` + `KEY_not_for_viewers.json`;
  - `kf1_after_A_hq.jpg`, `kf1_after_A_extras_hq.jpg`, `kf1_lantern_detail_hq.jpg`;
  - `REPORT.md`: seconds per command, the device used, warnings verbatim, the "removed KF1 flame lights" line per KF1 run, two lines of what is seen in each picture, and full tracebacks on failure.

## Note for the director
The owner's relayed line, *"hazır tripodan yaparken arka plan etkileşimli şeyler de olabilir"*: while assets are being generated with an outside generator, interactive background props could be made too. It does not belong to this package; I am passing it on for the vista or set-dressing packages.

## Process
- One render at a time, nice 10, two threads, at small sizes. The machine was nearly idle.
- No process of mine is left running.
- Every picture described here was opened.
- No git command that changes state.
- Scratch was kept in `/tmp/sunturn-flame` and the session scratchpad.
