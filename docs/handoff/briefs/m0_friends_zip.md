# PC round M0-F: THE FRIENDS' ZIP — the first packaged build, starting the feel lab, clean enough to leave this PC

From the creative director, 2026-11-28. For the helper session on the owner's PC.

## Why
The owner wrote today (translated): **"Make a page for playing the demo, I will send it to my friends"**, then
**"no, they will download it and try it, not in the browser"**, then **"prepare it directly as an exe"**. So the
first zip that leaves this PC is not the light maquette of `m0_pc_round.md` but **the feel lab (phase B)**: what he
saw running today. This round IS round M0 (`docs/handoff/briefs/m0_pc_round.md`, never run; round M0a ran today),
with the differences below. Where this file is silent, `m0_pc_round.md` rules: its sections 3 to 10, in its order.
Nothing here has run before on Windows: `Paketle.bat`, the cook, the staged data. Write what you saw, not what
should have happened.

**Sahip için (Türkçe, 3 satır; raporun ve son cevabın en üstüne):** paketin nerede olduğu (tam yol ve boyut);
kendi bilgisayarında bir kez nasıl deneyeceği (zip'e sağ tık → "Tümünü ayıkla" → `Sunturn.exe`); ve henüz
arkadaşlara GÖNDERMEMESİ gereken bir şey kaldıysa ne olduğu (aşağıdaki "temizlik" ve "ikinci kullanıcı").

## The differences from `m0_pc_round.md`

1. **Start it as the friends' edition:** `Sunturn\Paketle.bat arkadas` (the argument sets `MAQUETTE=2`: the staged
   copy of `probe.json` is replaced by `probe_feel.json`, and `tools\version.py stage-texts --edition friends` writes
   the friends' `OKU_BENI.txt`). Do not edit `set "MAQUETTE=1"` in the file. If the argument does not reach the
   script as written, the smallest fix, with its diff.

2. **Cleanliness: the retired music must not be in this zip** (`docs/legal/MUSIC_VERDICT.md`: the eleven ElevenLabs
   music pieces go into no build that leaves the PC; `m0_pc_round.md` §9 says the ordinary cook contains them
   because `DefaultGame.ini` always cooks all of `/Game/Sunturn/Gen`). Before the cook:
   - list what `/Game/Sunturn/Gen` holds on this PC (folders, counts, total size) and where the eleven music assets
     are (`Sunturn/SourceAssets/audio/music/` has their source names);
   - keep them out of THIS cook by the least invasive way that works: `+DirectoriesToNeverCook=(Path="...")` in
     `Sunturn/Config/DefaultGame.ini` if they have a folder of their own (you may commit that line; say so), else
     move those `.uasset` files out of `Content` for the cook and back afterwards (report both moves);
   - **prove it:** list the packaged containers (`UnrealPak.exe <the .pak or .utoc> -List`, or the cook's own
     manifest) and search for every music id: the count must be 0. Put the command and its result in the report.
     If you cannot prove 0, the build card says `music: NOT PROVEN ABSENT` and the Turkish lines tell the owner
     not to send the zip.
   - In the same listing: name every `/Game/Sunturn/...` asset that IS in the zip (a table by folder: count and
     megabytes), so the director can check each family against `docs/legal/LICENSES.md`. Anything made from
     Epic's sample content or the Marketplace: name it.

3. **What must open:** the unzipped `Sunturn.exe`, double-clicked with no arguments, opens the feel lab, phase B
   (the white strip with the lamp posts; the label "… oyunun görüntüsü değildir"), full screen. One strike (J)
   gives its contact; Esc quits. Use `m0_pc_round.md` §7a's Turkish path and its boot-time script (the floor of 12
   suits a night start; the lab starts by day, any floor works). Do NOT clear the NVIDIA shader cache (the owner
   is not here to agree). Also write down: frames per second in the lab on this PC if the build shows or logs
   them, and the GPU memory in use (`nvidia-smi`), so that the page can state an honest requirement.

4. **The read-me's three unverified lines** (`tools/version.py`, `README_FRIENDS_LINES`): (a) the prerequisites
   installer really is at `Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe` in the archive; (b) the keys it
   lists are the keys the packaged build answers to (try each on the keyboard once); (c) where a session record
   (`SunturnFeel_<date>.txt`) lands in a packaged build, and whether that file, or any other file the game writes
   or the zip contains, holds this PC's user name or a path under the owner's profile (search the unzipped
   folder and `%LOCALAPPDATA%\Sunturn\` for the user name; report the count, never the name: write
   `%USERPROFILE%`). Correct the lines in `tools/version.py` if they are wrong and commit that.

5. **The second Windows user (§7b) is required before friends get this.** The owner is away. If he has not typed
   his consent in your session, do not create an account: write `second user: not tried (waiting for the owner)`
   on the build card and put the one Turkish sentence he must type at the end of your Turkish lines. Everything
   else proceeds without him. §8 (Mark-of-the-Web, Defender, long paths) you do: its SmartScreen screenshot and
   exact Turkish title matter more than ever for this edition.

6. **The zip stays on this PC.** Do not upload it anywhere, do not commit it, do not put it in OneDrive. The
   owner decides where it goes; the director prepares the download page separately. Tell him its full path.

7. **Shipping keys.** The F-keys and the console are not disabled in code yet (`docs/BUGS.md` B-002): say what
   F1, F2, F5, F9 and the console key do in this build. They are not a reason to stop.

## Lean
The account's weekly usage is nearly spent (reset 5 December). Read `m0_pc_round.md` section by section as you
reach each step, not in advance. Verify a switch by searching the automation tool's sources for its exact name,
not by reading files. Run long steps in the background and wait for them. One cook; a second only if the first
failed.

## Report
`docs/handoff/pc_runs/<date>/m0f/REPORT.md`: the three Turkish lines; `m0_pc_round.md`'s build card with two more
lines (`music: 0 of 11 in the containers (proved by <command>)` or `NOT PROVEN ABSENT`; `starts: feel lab phase B
/ something else`); then §3, §3b, §4, §5, §6, §7a, §8 as that brief asks; the asset table of point 2; point 4's
three answers; every fix with its diff. Commit and push the report and the allowed edits (`Paketle.bat`,
`DefaultGame.ini`, `DefaultEngine.ini` for §3b, `tools/version.py`), never the zip or the staged folder.
