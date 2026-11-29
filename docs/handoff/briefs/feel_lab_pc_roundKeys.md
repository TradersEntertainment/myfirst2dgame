# PC round brief, the default keys: one hand on W A S D, the other on the mouse

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 for the director by the
engineer of `docs/handoff/briefs/keys_defaults.md` (report `docs/handoff/reports/keys__defaults.md`). Small: one build,
four silent replays, one still, then keys by hand. How the game is started: `docs/handoff/briefs/pc_silent_path.md`
(**binding**: its rules, its launch line, its watchdog, never `-log`, `-nosound` on every start). Can ride along with
any other round that builds the same commit. Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundKeys/REPORT.md`.

**Sahip için (Türkçe):**
1. Laboratuvarın tuşları tek düzene geçti: sol el W A S D ve çevresinde, sağ el farede. A / D koş, Boşluk (ya da W)
   zıpla, sol tık vur, sağ tık (ya da F) kapa, S aşağı; koşarken S + sol tık sırıkla atlar, aynısını tek tuşla Sol Ctrl
   ya da orta fare tuşu yapar; Shift yürü; R'ye üçte bir saniye basılı kalınca başa dönersiniz (E artık bunu yapmaz).
2. Ekranın sağ altındaki satır artık her tuşun ne yaptığını yazar. Oyun kolu değişmedi.
3. Ekran boşken (siz bilgisayarda değilken) yardımcı her tuşu elle dener; Türkçe klavyenizde bir tuş yanlış yere
   düşerse bunu yazar.

**Three Turkish lines for the owner first** in your report (build clean or not; the four replays to their digests or
not; every key by hand answered or which did not).

**Nothing below has run in the engine.** Linux: the lab's suite in five configurations, the mock compile and its
self-test, and the gate (working-tree mode) are green; the four records replay byte for byte to the digests below.

## 1. What changed (shell only; no rule, no record, no `feel.json` number)
| where | what |
|---|---|
| `Shell/SunturnPlayerController.cpp` | the lab's fields only: W also jumps; **Left Ctrl** and the **middle mouse button** hold down and strike while held and press strike on their press (the one-key vault); **R** is polled into the new `bBackKeyHeld`; **E no longer gives the lab's hands** (E stays the garden's interact). Gamepad, garden fields, replay switches untouched |
| `Shell/SunturnProbeDemo.cpp`, `SunturnProbe.h`, `SunturnFrame.h` | the director runs `stdemo::HoldToFire` on R: held 0.33 s, it is the lab's hands press once (back to the start, as pad B) |
| `Shell/Demo/st_feel_lab.*` | `stdemo::HoldToFire` (portable, tested natively: `back_key_hold`) |
| `Content/Sunturn/Data/probe_feel.json` | the new key lines (Turkish two lines, English one) |
| `Hisset.bat` | its key lines |
New engine names, **unverified until this build**: `EKeys::R`, `EKeys::LeftControl`, `EKeys::MiddleMouseButton`.

## 2. Pull, build
Close the editor. Pull. `Sunturn\Derle.bat`: expected **0 errors, 0 warnings**; report every one. If one of the three
key names does not compile, report the error line; fix nothing beyond the smallest change, reported as a diff.

## 3. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each: A `687493cdf1204f21` (17 marks, events 137/137), B `e8476e68a6db4556`
(19 marks, 95/95), goal `34c1bfed92fb8254` (8 marks, 50/50), the showpiece `feel_playthrough_breath_replay.txt`
`8425b391d40eb753` (29 marks, 128/128). Then **one** start of B with `-SunturnDemoReplayKeys` added (the record's levels
pass through the controller; its back-to-start goes through pad B's path, never R): the digest must be the same and
`replay keys: ... got [...]` warnings must be **0**. A mismatch is a real fault: report the first bad mark; fix nothing.

## 4. One start still with the new key line
One silent start at the zone-2 start: `-SunturnShot=3 -SunturnShotName=Keys_start -SunturnShotQuit`. Keep it as
`Keys_start.jpg`. Report: are the three lines in the bottom-right panel whole (no glyph boxes: `ı ş ğ ç ö ü`, the
en dash in `1–5`, the apostrophe in `R'ye`), and does any line run past the panel's right edge or the screen's? The
lines must read exactly:
- `A / D koş · Boşluk zıpla · sol tık vur · sağ tık kapa · koşarken S + sol tık (ya da Ctrl) sırıkla atla`
- `Shift yürü · R'ye uzun bas: başa dön · Esc çıkış · 1–5 ayar · T titreşim · F1 sayılar · Yukarı ok kamera · F5 feel.json`
- `A/D run · Space jump · left click strike · right click cap · running, S + left click (or Ctrl) vault · Shift walk · hold R restart · Esc quit · 1–5 setting · T rumble · F1 numbers`
Measured on Linux with `ui.ttf`: 711, 852 and 967 pixels against 968 inside the panel; the English line is tight.

## 5. Keys by hand (only when the screen is free: the owner is not at the PC)
Start plain `Hisset.bat` (phase B, zone 2). For each key, one line: answered as expected / not / something else. On
the owner's **Turkish keyboard** (letters are bound by letter, not by place: say where R is on it).
| key | expected in the lab |
|---|---|
| A / D | run left / right (the arrows too, unshown) |
| Space, **W** | jump (W exactly like Space; W must not do anything else here) |
| left mouse button | strike (J too, unshown) |
| right mouse button, F | the cap; held 0.6 s at a lamp, put it out (K too, unshown) |
| S + left click while running | the vault |
| **Left Ctrl** while running | the same vault on one key |
| **middle mouse button** while running | the same vault |
| Left Ctrl in the air over iron | the plant (it is S + strike) |
| Left Shift held | walk |
| **R** tapped quickly | **nothing** |
| **R** held about 1/3 s, standing | back to where the session began; once per hold |
| **E** | **nothing in the lab** (it is the garden's interact) |
| 1 to 5, T, F1, F5, the up arrow, Esc | as before |
Also say whether Left Ctrl does anything of the engine's own (a console, a capture) and whether the middle mouse button
answers on the owner's mouse. Then one start of the garden (as earlier rounds started it), and confirm **E, Q, Tab, Shift,
the wheel, W / S and the arrows** do what they did; R, Left Ctrl and the middle mouse button do nothing there.

## 6. The owner's copy, without a zip (added by the director; read `docs/handoff/briefs/pc_play_without_zip.md`)
When sections 2 to 4 are clean: **`Sunturn\Paketle.bat oyna`** (the new mode, written on Linux, never run: this is its
first run and a test of the script). The music pieces and `Gen/Meshes` are parked before the cook and brought back
after it exactly as in the earlier rounds. Report: what the script printed at its end; that `C:\Sunturn\Oyun\Sunturn.exe`
exists and the version file under `C:\Sunturn\Oyun\Sunturn\Content\Sunturn\Data\version.json` names this round's
commit; that `C:\Sunturn\Oyun_eski` and the stage folder are gone and no zip was made; the container listing proof
(`mus_` 0, `Gen/Meshes` 0, `Gen/Body/` and `Gen/Kit/pk_` present) from `C:\Sunturn\Oyun\Sunturn\Content\Paks`. If the
owner is playing, the script ends with code 2 and touches nothing: wait until his game is closed (never close it),
then do the two moves the script would have done and say so. **The first line of your report tells the owner, in
Turkish, that the new keys are in the game he starts with `C:\Sunturn\GUNDONDU.bat`** (or that they are not yet, and why).
