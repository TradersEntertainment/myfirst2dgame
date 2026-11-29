# The default keys — a layout a newcomer finds without being told

From the creative director, 2026-11-29. One engineer; small. Working copy: the one the director names.

## Why
The owner played the build and wrote: **"default klavye seçimleri pek akıllıca durmuyor, onları da düzelt"** (the
default keyboard choices do not look very clever; fix them too). He is right. Today (the feel lab):
A / D run, Shift walk, Space jump, **J** strike, **K** the cap, **S** down, **S + J while running** the vault,
**E** back to the start, the up arrow a camera look; the help line on the screen names only some of them
("Boşluk zıpla · J · K · S · koşarken S+J"). What is wrong with it: the three action keys are not named; the vault
is a two-hand chord; the key that throws her back to the start sits beside the run keys (E, next to D) and is the
same key the garden uses to interact; the left mouse button already strikes but nobody is told; a player who runs
with the arrow keys has no jump or strike under the other hand.

## The layout (all of it active at once; nothing is chosen in a menu)
| verb | keys |
|---|---|
| run | A / D, and ← / → |
| jump | Space, and **Z** |
| strike | J, **X**, the left mouse button |
| the cap (Kapa; held: Söndür) | K, **C**, the right mouse button (F stays) |
| down | S, and **↓** |
| the vault while running | **L**, and **V**: one key that does exactly what S held with a strike press does today (the rule is not touched: the shell holds "down" while the key is held and presses "strike" once on its press) |
| walk | Shift (held) |
| back to the start (the lab) | **R**; E no longer does it in the lab (E stays what it is in the garden) |
| the lab's own keys | as they are: 1 to 5, T, F1, F5, the up arrow's camera look, Esc |

Three ways to sit at it, each complete: A / D with the mouse; A / D with J K L; the arrows with Z X C V.
Read `docs/design/ACTION.md` for what each verb is (its Turkish names are the game's own: Kapa, Söndür) and the
shell's `Shell/SunturnPlayerController.cpp` for how keys become the lab's inputs today. The gamepad's buttons do not
change. If a key of this table already means something in the garden (the game's first chapter uses E, Q, Tab,
Shift, the mouse wheel, W / S and the arrows), say so and keep the garden's meaning there: the lab's and the
garden's inputs are separate fields of one controller; make no key do two things in one place.

## The help line names every verb
Two lines, Turkish first, the English line under it as today, short enough for 1920 pixels at the size it has:
- `A / D koş · Boşluk zıpla · J vur · K kapa · S eğil · L sırıkla atla · Shift yürü`
- `fare: sol tık vur, sağ tık kapa · oklar ve Z X C V de olur · R başa dön · Esc çıkış · 1–5 ayar · T titreşim · F1 sayılar`

(Adjust the wording to what fits and to what the keys truly do; the vault's old chord need not be printed.) The
help text is written by `native/demo/feel_tool.cpp` into `probe_feel.json`: regenerate it.

## What must not move
The rule, the records and their four digests (a record stores the lab's inputs, not keys). The replay switches
(`-SunturnDemoReplay`, `-SunturnDemoReplayKeys`). The gamepad. The garden's keys.

## Done when
`make -C native/demo test JOBS=2` is green in five configurations, `bash native/mock_compile.sh` and its selftest
are green (the selftest's mutations name lines of `SunturnPlayerController.cpp`: repair an anchor you move, never
delete a case), `probe_feel.json` is regenerated, the gate in working-tree mode is green, and
`docs/handoff/reports/keys__defaults.md` says in a table which key does what in the lab and in the garden, which
Unreal key names you used and where each was already used in the shell, and what only the PC can verify (every
key by hand, on the owner's Turkish keyboard). A short section for the PC brief
(`docs/handoff/briefs/feel_lab_pc_roundKeys.md`): build, the four replays to their digests, one start still that
shows the new help line, and the list of keys to try by hand when the screen is free.

## Rules
The shell is thin and conservative: every new line repeats a pattern the file already uses (an `EKeys` name the
project has not used before is checked against the engine's documentation and added to `docs/ue_api_facts.json`
as unverified until the PC has built it). Never run a state-changing git command. At most 2 build jobs.
