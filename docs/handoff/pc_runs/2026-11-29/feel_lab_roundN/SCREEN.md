# Round N, the items that need the screen (2026-11-29)

**Sahip için (Türkçe):**
1. Kare hızı ve el resimleri bu sefer alındı: oyun 2560×1440'ta saniyede 108-121 kare.
2. Yeni zip'in ilk açılışı yarıda kaldı: oyun 5 saniyede açıldı ve göründü, ama ilk tuştan hemen önce bilgisayarda senin hareketini gördüm. Oyunu kapattım, tuş göndermedim; deneme klasörü silindi.
3. Bu turda ekran resimlerinin hepsi önce "bu gerçekten oyunun görüntüsü mü?" diye denetlendi. Saklananların hepsi yalnızca oyunu gösteriyor.

**Changed:** nothing committed except this file and its stills. No configuration, facts, data or code file.

## How it ran

- **The waiter:** it exited 0, and the guarded script read **637 s** of idle.
- **The new rule:** before the first key and before every kept still, the capture itself had to prove it was the
  game's own frame. The proof, measured on a 192×108 reduction:
  - a dark top band (the sky and the HUD plate);
  - a frame that is not black;
  - the HUD's key panel at the bottom right (a dark plate, with text peaking above 70).
- **The proof was tested first** on five real game frames (all pass) and on a black frame, a browser-like bright top
  band, and a splash on black (all fail). A capture that failed would have been deleted unread.
- **Before every key:** rule 1 (the foreground window belongs to the game's process), and no input newer than the
  script's own last key. Every start had `-nosound`.

## What was done

**The editor's game** (`-game -fullscreen -nosound`, 2560×1440):
- The game's frame was proved **16 s** after the start, and no key went before that.
- **Every still the script tried to keep passed the proof;** none was dropped.

**F1's frame rate** (the engine's own counter on the F1 page):

| where | still | fps |
|---|---|---|
| zone-2 start, x 53.3 | `screen_f1_x53.jpg` | **113** |
| just after a jump with a strike in the air, back on the ground at x 53.3 | `screen_f1_breath_air.jpg` | **121** |
| east end, x 90.23, after holding D 4.5 s | `screen_f1_east.jpg` | **108** |

- For comparison: round K measured 139 at x 54, on-screen, at the same resolution. The scenery line now reads
  `138 static instances in 32 groups, 82 props, 2 lights`.
- I could not reach the long line's busiest place by hand. x 90 is the nearest I stood.

**F1's breath line: not readable.**
- The capture after the jump and strike shows her already landed (`faz / phase grounded`).
- The F1 page's own rows near `nefes / breath` are overlapped by the engine diagnostics' long
  `slot emission: bkd_serit_* ...` lines, which run across the right-hand panel at 2560×1440.
- What is legible: `donma / hit-stop - 0/120 [on]` and `ribbon 0.00 m`.
- **For the HUD:** the diagnostics column is now wider than its half of the screen and overwrites the numbers page.

**The hand stills and the eye checks:**
- **Pictures:** `screen_hand_standing.jpg`, `screen_hand_standing_1s.jpg`, `screen_hand_run.jpg`,
  `screen_hand_apex.jpg`, `screen_hand_landing.jpg`, `screen_hand_turn_a.jpg`, `screen_hand_turn_b.jpg`.
- **At rest:** within one second she goes from standing with the staff beside her to lifting and tilting it over her
  head, her weight on the other leg. **She is visibly alive at rest.** Two stills cannot show breathing itself.
- **At a run:** the pole is held low in one hand, trailing; her arms are in the stride.
- **The turn at a run** (D, then A; `turn_a` / `turn_b`, 160 ms apart): she is turning in place with the pole
  swinging. **From two stills I cannot say whether her feet stay planted or spin.** That needs a moving picture.
  The about-face from a stand was not taken in this run.
- **Apex and landing:** taken at fixed delays after Space. In this run they show her near the ground, not at the
  apex, so they are weak evidence.

**The zip's first start (`Gundondu_0.1.0_6eb2a76.zip`): not completed.**
- Extracted fresh to `C:\Users\Public\Masaüstü\Oyun Deneme N\` (79 files) and started with `Sunturn.exe -nosound`.
  The window came up after 5 s, and the game's frame was proved 2 s later.
- `screen_zip_start.jpg` shows zone 2 at dusk with the stone strip and her. It was taken before any key.
- **Just before the first key (Space), the script saw input that was not its own:** the owner was back. It sent
  nothing and ended the game by its id (`STOPPED: OWNER INPUT SEEN`, `game ended by its id`).
- After the game had exited, the test folder was deleted (`Test-Path` → False).

## Not done

- The zip's Space / J / Esc.
- The breath line on F1.
- The F1 reading at the long line's busiest place.
- A judgement on planted feet in turns.

Nothing is running.
