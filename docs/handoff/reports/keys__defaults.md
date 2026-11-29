# The default keys — progress log and report

Brief: `docs/handoff/briefs/keys_defaults.md` (the corrected version: ONE layout, the left hand on W A S D and the
keys round it, the right hand on the mouse). Working copy `/home/user/wt/east`. 2026-11-29.

## Log
- Read the brief, the controller's PollInput, the director's FeelToLabInput / ToFeelReplayKeys, the lab's hands
  (back to the start) in `st_feel_lab.cpp`, the help text in `feel_tool.cpp`, the test `no_teaching_text`.
- The owner's correction arrived before any line was written: nothing of the first version (J K L, Z X C V, the
  arrows) was built.
- Controller, director, portable hold, help lines, Hisset.bat, KURULUM 13 / 13b, the friends' README lines
  (`tools/version.py`), the facts (json + md), the PC brief `docs/handoff/briefs/feel_lab_pc_roundKeys.md`: written.
- Checks: see "Verification" (filled in as they finish).

## Before: what each key did (lab = the feel lab, `probe_feel`; garden = the first chapter / garden demo)
| key | lab before | garden (unchanged) |
|---|---|---|
| A / D, ← / → | run (arrows also the rumble page's prev / next edges) | walk left / right (MoveX); Tab + A / D turns the hour |
| W / S, ↑ / ↓ | S = down; W nothing; ↑ = camera 21 / 15 m (page closed) or "play all"; ↓ = page "floor" | MoveY (W / ↑ up, S / ↓ down) |
| Space | jump | nothing |
| Shift (either) | walk | hurry |
| J, left mouse button | strike | nothing |
| K, right mouse button, F | the cap (held: put out) | nothing |
| S + J (or S + left click) while running | the vault (in the air: the plant) | — |
| E | **back to the start** (the lab's hands, grounded only) | **interact** (latched) |
| Q, Tab, wheel | nothing | Lokum, astrolabe, hour notches |
| 1–5, T, Enter, F1, F2, F5, F9, Esc | blind choices, rumble page, page play, overlay, quality, reload, report, quit | F1 / F2 / F5 / F9 / Esc the same shell keys |
| R, Left Ctrl, middle mouse button | nothing | nothing |

## After
| key | lab now | garden |
|---|---|---|
| A / D | run (← / → still run, unshown) | unchanged |
| Space, **W** | jump (W: the lab's jump field only) | Space nothing; W still MoveY up |
| left mouse button | strike (J still, unshown) | nothing |
| right mouse button, F | the cap (K still, unshown) | nothing |
| S | down | MoveY down |
| S + left click while running | the vault (in the air: the plant) | — |
| **Left Ctrl**, **middle mouse button** | the one-key vault: down and strike held while the key is, a strike press on its press (in the air: the plant) | nothing |
| Left Shift (held) | walk (Right Shift still, unshown) | hurry |
| **R held 0.33 s** | back to the start, once per hold (a tap does nothing) | nothing |
| **E** | **nothing** | interact (unchanged) |
| 1–5, T, ↑ camera, F1, F5, Esc | as before | as before |
Gamepad: unchanged (A jump, X strike, LB cap, stick down, B back to the start, View the rumble page, d-pad nav).
No key does two things in one place: W's jump is a lab field the garden never reads, and MoveY is a garden field the
lab never reads (checked: nothing in `Shell/` reads `MoveY` or `bInteract` for the lab; nothing outside the lab reads
the lab's fields).

## How the one-key vault is made without touching the rule
In `PollInput`, `bVaultKeyNow = LeftControl || MiddleMouseButton` is ORed into `bDownNow` and `bStrikeNow`, and their
presses into `bStrikeEdge`. The lab receives exactly what S held with a left click held gives it (`down`, `strike_held`,
`strike_pressed` on the press frame). `st_strike` decides vault / plant / nothing as it always has. Under
`-SunturnDemoReplayKeys` the recorded levels replace all of it, as before.

## Back to the start on R held
The controller only polls R into a new level `FSunturnInput::bBackKeyHeld` (false under `-SunturnDemoReplayKeys`).
The director runs a new portable `stdemo::HoldToFire` (`Shell/Demo/st_feel_lab.*`, 0.33 s in whole microseconds, once
per hold, NaN / negative dt add nothing) and on the frame it fires sets the lab's `hands_pressed` / `hands_held` (with
`pad` false): the same input pad B gives, so the lab and its records see nothing new. Native test `back_key_hold`.

## Unreal key names new to the shell
| name | used for | already in the shell? | facts |
|---|---|---|---|
| `EKeys::R` | back to the start (held) | no | added to `docs/ue_api_facts.json` (KNOWN; note: unverified until the keys PC round) and `docs/UE_API_FACTS.md` |
| `EKeys::LeftControl` | the one-key vault | no | same |
| `EKeys::MiddleMouseButton` | the one-key vault | no | same |
| `EKeys::W` | the lab's second jump key | yes: `PollInput`, KeyboardY (garden MoveY) | — |
| `EKeys::LeftMouseButton`, `RightMouseButton`, `F`, `S`, `SpaceBar`, `LeftShift` | as before | yes: `PollInput` (lab fields) | — |
Epic's online EKeys pages are script-rendered and could not be read from this machine; the names are the long-stable
InputCoreTypes.h members (letters A..Z, LeftControl, MiddleMouseButton).

## The help lines (probe_feel.json, regenerated)
- `A / D koş · Boşluk zıpla · sol tık vur · sağ tık kapa · koşarken S + sol tık (ya da Ctrl) sırıkla atla`
- `Shift yürü · R'ye uzun bas: başa dön · Esc çıkış · 1–5 ayar · T titreşim · F1 sayılar · Yukarı ok kamera · F5 feel.json`
- English: `A/D run · Space jump · left click strike · right click cap · running, S + left click (or Ctrl) vault · Shift walk · hold R restart · Esc quit · 1–5 setting · T rumble · F1 numbers`
Measured with `ui.ttf` (pillow): 711 and 852 px at 17 px, 967 px at 13 px; the panel's inside is 968 px. (The old
English line measured 1057 px: it already ran past the panel.) "S eğil" of the brief's draft was not used: down alone
does not crouch her (it only keeps her speed, A1.6), so S is named where it acts, with the click. "basılı tut" is
written "uzun bas": the test keeps "basılı tut" banned (it was the phase-A hint "hold jump longer").

`no_teaching_text`: the director's brief lifts decision 3 for the key line only. The test now lets "sırık / sirik /
strik / vault" stand in the HUD's `help` / `help_en` and Hisset.bat's `Tuslar:` / `Keys:` lines, keeps every other
banned word there, keeps the whole list everywhere else, and adds checks that the key lines name every verb and no
longer show E, J or K.

## Verification (2026-11-29, this working copy; HEAD 9996937 = the director's snapshot "wip: pass Keys (snapshot 1)")
- `make -C native/demo test JOBS=2`: **all configurations passed** (gcc17 gcc20 clang17 clang20 asan); feel lab 54
  tests / 755 checks in each (new `back_key_hold`; `no_teaching_text` reworked as above), phase B 24 / 243, replay 7 /
  275, body 8 / 135, wear 6 / 86; `--trace feel` byte-equal across the five.
- The four records are not touched (`git diff` on `native/demo/*.txt` and `Data/*_replay.txt` is empty) and replay to
  A `687493cdf1204f21`, B `e8476e68a6db4556`, goal `34c1bfed92fb8254`, showpiece `8425b391d40eb753` (the suites'
  digest tests, breath style on and off, with and without her measures).
- `make -C native/demo probe_feel`: regenerated; only the `help` / `help_en` lines changed.
- `bash native/mock_compile.sh`: all passed (uht_lint 0 errors, 11 warnings, all pre-existing kinds; facts-evidence 0 false).
- `bash native/mock_compile.sh --selftest`: 52 / 52 injected errors caught. No anchor moved (no case names the input lines).
- Gate, working-tree mode (`GATE_JOBS=2 GATE_TMP=/tmp/keys-gate-east`): **green**, 613 s, every step green
  (tree, snapshot, core, mock, mock-selftest, setup, data, sim-check, sim-clips, solve, assets, toolchain).

## Only the PC can verify
Every key by hand on the owner's Turkish keyboard (R's place; Left Ctrl free of engine shortcuts; the middle mouse
button answering), that the three new key names compile, that R's 0.33 s feels right, the help panel's glyphs and
width in the engine's font rendering. Brief: `docs/handoff/briefs/feel_lab_pc_roundKeys.md`.

## Not done
- `docs/design/ACTION.md` §2.2's keyboard column still lists J / K / E: a design document, left to the director.
