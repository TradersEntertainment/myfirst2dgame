# Brief: THE EVENING LANE — metrics, one greybox lane, a tuning panel, and an evening run in the owner's hands

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior level
designer and gameplay engineer on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults with a real action layer
(`docs/design/ACTION.md`, "Tek Nefes", signed). Gap plan row Q09, rank 7; it absorbs AD-01 (metrics and the first
lane), AD-02 (fun in the owner's hands) and AD-03 (the live tuning panel). **Start part 1 tonight; parts 2–4 after the
feel lab's phase-A gate** (task 22, workflow running) and with the packaging dry run of `m0-ship-proof`. Say how big
each step is.

## Why
The owner's first binding instruction was *"let me play a demo at the first possible moment"* and his fourth *"focus
on it being fun."* The critics found that nobody owns the town's traversal geometry — the thing an action-adventure is
made of — and that in the technology plan the owner first plays at week 4–6. This package puts one evening run in his
hands as soon as the body exists, measures whether it flows, and lets him fix "floaty" himself in ten seconds. It is a
**test, labelled as one** ("kroki — oyunun görüntüsü değildir"), never shown as the look.

## Read first
1. `docs/QUALITY_BAR.md` §1 (G-1…G-3, G-11), §0 ("shown to the owner" and its one exception), §10 T-4.
2. `docs/quality/addendum_round1.md` AD-01, AD-02, AD-03; `addendum_round2.md` AD-53 (the golden slice this lane grows into).
3. `docs/design/ACTION.md` all (§2.3 body numbers, §2.6 upper and lower lines, §4.1 chains, §6 rumble, §7 pacing, A9 strike
   points, A11 karaltı, A14 the void and assists); `docs/handoff/briefs/feel_lab.md` (the strip, the phases, the gates, the
   files) and the feel lab's latest report in `docs/handoff/reports/`.
4. `Content/Sunturn/Data/feel.json`, `probe_feel.json`; `Core/st_body.*`, `st_feel.*`; `Shell/Demo/` and `native/demo/`
   (how the lab is built and replayed; `feel_tool`); `Sunturn/Hisset.bat`.
5. `docs/design/saatli/entry_A-dial.md` (the town ring until the synthesis is signed), `research_hub-design.md`.

## Where you write (and nowhere else)
`docs/design/level/**` (METRICS.md, the lane's beat map), `pipeline/level/**` (Blender metric kit and the flow meter),
`previews/level/**`; the lane as **new** demo files `Shell/Demo/st_lane.{h,cpp}` and `Content/Sunturn/Data/probe_lane.json`
plus additions to `native/demo/` (coordinate with the feel lab's engineers through the director — never edit their
files); the tuning panel as new files `Shell/Demo/st_tuning_panel.{h,cpp}` and `Content/Sunturn/Data/tuning_pages.json`;
`Sunturn/Kosu.bat`; `docs/handoff/briefs/evening_lane_pc_round.md`; the owner's card `docs/handoff/playtests/KOSU_KARTI.md`.

## Deliver
1. **METRICS.md** (tonight, desk): the metric sheet derived from `feel.json` — jump height and length at walk and run,
   ledge-grab reach, mantle, plant and vault heights and gaps, bounce chains at each tempo, run-up to full speed, stair
   rise/tread rhythm, minimum landing pad, safe drop, lamp spacing in seconds at run speed — and a Blender metric kit of
   grey blocks snapped to those numbers.
2. **One greybox evening lane (~90 s)** in the lab: three lamps, one iron-bell chain, an upper and a lower line with
   their risk and reward, sightline to the next lamp from every landing, one karaltı stand-in to lift (the feel lab's
   phase-D stand-in if it exists, else a person-shaped shape — never a column), Lokum settled as the chain's start; a beat
   map (where she runs, breathes, looks, climbs, chains).
3. **A flow meter** (`pipeline/level/flow.py`): from replays, speed over distance; flags stops > 1.5 s that are not
   authored beats and chain gaps that break a 3-link rhythm; next goal visible ≥ 80 % of run time.
4. **The tuning panel** (development builds only, compiled out of Shipping): pages Beden, Kamera, Yaylar, Titreşim;
   d-pad or keyboard to pick and nudge a value with live effect; reset per value; "Kaydet" writes
   `Saved/tuning/<date>_<name>.json` as a diff; every session records its input replay and value changes so a Linux agent
   can replay the owner's exact feel; a Turkish half-page "Zıplama yüzer gibiyse ne değiştirilir" (five complaints → two
   values each).
5. **The owner's zip** "Akşam koşusu — kroki 1": packaged through the m0-ship-proof path, labelled as a test; the card:
   plug in the pad, play three times, five 1–10 scores (fun, control, weight, rumble, "bir daha oynar mısın?") and one
   sentence; the log and replay come back as files to `docs/handoff/playtests/<date>/`.

## Conditions
Core code only through the feel lab and core team (TECH_SPEC §4.1); demo code portable and natively tested; `make -C
native/demo` and `bash native/mock_compile.sh` green; one build at a time on the 4-core machine. Nothing Unreal-side runs
here — the PC helper builds and packages from your brief. No state-changing git; no names into outside services.

## Done means
The lane passes the flow meter; the owner has played the zip on his PC and his scores are filed; any score < 6 has
opened a tuning task (written in your report) before more art is spent on evenings; the owner changed one value with the
panel, felt it within 10 s and saved it, and the saved diff was merged with a passing test; the panel is absent from a
Shipping build (checked by the PC helper).

## Final answer (plain text, complete — it is saved as your report)
The metric sheet in ten lines; the flow meter's numbers; the owner's scores and sentence verbatim; the tuning diffs he
saved; what the lane teaches about the town's streets (three rules for the greybox of every later street); what you could
not check.
