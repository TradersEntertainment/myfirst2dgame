# Feel lab round J2, first half (motion layer, the goal, the strip): PC report, 2026-11-28

**Sahip için (Türkçe):**
1. **Evet: `Sunturn\Hisset.bat`a çift tıklayınca yeni zıplama, hareketli figür ve sol üstte lamba sayacı ("Lambalar 2 / 6") açılıyor.** Bilgisayar hazır.
2. Bütün lambaları yakınca gökyüzü akşama dönüyor ve "Hepsi yandı" ile süren yazıyor. E ile yeniden başlarsın.
3. Arkadaşlara gidecek zip bu turda yapılmadı; sokak arka planı bitince bir kez yapılacak. Eski zip'i gönderme.

**Changed in this round:** nothing on the PC. No code, configuration, facts or data file was changed. HEAD is `934b045`.

**Blocked once:** my permission system refused one command: **"Remove-Item on system path '"D:\Epic' is blocked. This
path is protected from removal."** That command only cleared old replay pictures; the checker misread the engine's
path. I did not retry the deletion. The batch ran without it and copied each run's pictures by their timestamps.

## Build

`Build.bat SunturnEditor Win64 Development`: **Result: Succeeded, 0 errors, 0 warnings**, 25 s, 11 compiles. No change.

## Replays (logs: `*_log.txt`)

| run | loaded | marks | events | final digest | keys |
|---|---|---|---|---|---|
| (a) A | 5564 steps, 17 marks, 137 events, 5 retunes | 17 OK | 137/137 | `687493cdf1204f21`, **RESULT OK** | — |
| (b) A + keys | the same | 17 OK | 137/137 | `687493cdf1204f21`, **RESULT OK** | no warning; 17 frames waited |
| (c) B | 4122 steps, 19 marks, 60 events | 19 OK | 95/95 | `e8476e68a6db4556`, **RESULT OK** | — |
| (d) B + keys | the same | 19 OK | 95/95 | `e8476e68a6db4556`, **RESULT OK** | no warning; 19 frames waited |
| (e) goal | 2974 steps, 8 marks, 36 events | 8 OK | 50/50 | `34c1bfed92fb8254`, **RESULT OK** | — |
| (f) goal + keys | the same | 8 OK | 50/50 | `34c1bfed92fb8254`, **RESULT OK** | no warning; 8 frames waited |
| garden + keys | 2339 updates, 10 marks | 10 OK | 71/71 | `a94078ac4b25c0dc`, **RESULT OK** | 4 frames waited |

Every mark digest matched the brief's list.

## Stills (1920×1080, q90)

| file | what I see |
|---|---|
| `hand_a_start.jpg` (plain `Hisset.bat`, start) | **"Lambalar 2 / 6 · Lamps 2 / 6"** under the title at the top left. Readable at a glance, cream on the sky, nothing overlapping. Posts 1 and 4 are lit (2 of 6). |
| `hand_b_after_strike.jpg` (2 s after one J at post 1) | **"Lambalar 2 / 6 · Lamps 2 / 6 · 0:02"**: the clock started at the strike. The count stays 2, because taking post 1's flame onto the pole lights no new lamp. The pole tip glows. No overlap. |
| `hand_d_in_air.jpg` (0.25 s after Space) | She is in the air beside post 1: knees tucked, the pole up, the coat tail trailing. A jump pose, not a standing pose lifted. A single frame cannot show whether the poses blend or snap. **Dust:** none visible in this frame. |
| `hand_e_after_runs.jpg` (after two running jumps) | She is past post 3, by the swinging signs; the clock reads 0:09. |
| `e_04_g4_post6.jpg` (goal record, mark `g4_post6`) | **"Lambalar 4 / 6 · Lamps 4 / 6 · 0:05"**, exactly as the brief says. Readable at a glance, no overlap. |
| `e_07_g7_again.jpg` (goal record, the end) | **The sky is at dusk**: dark blue, the lamps warm, and the scene reads clearly as evening. The lines **"Hepsi yandı · 0:20"**, **"En iyi · Best 0:20"** and **"E: yeniden · E: again"** are cream at the top left and readable on that sky. **Two things almost vanish on the dark sky:** the grey title "His laboratuvarı — hareket denemesi" at the top, and "Bölge 2 / Zone 2" at the bottom left. |
| `hand_f_zone1_start.jpg` (`Hisset.bat A`, start) | Zone 1's start: she stands at the foot of the tall wall, with the garden steps, the 1.2 m block and the floating platform to the right. **The tall pillar at the left runs through the title text**, making the title hard to read there. The 1.9 m gap is not in this frame (it lies to the right, beyond the ledge), so I cannot say from the still where it lies. |

## By hand (keys held with Windows' `keybd_event`; nobody at the keyboard)

From `hisset_B_log.txt`, plain `Hisset.bat`:
- **The strike:** `lab 7.54s: contact port pole_takes_copy (post_1.port) hour 18:30 at x 54.00 y 1.74`.
- **The standing jump:** `took_off jump vy 7.70 at x 53.30 y -0.46` → `landed light 9.46 m/s at x 53.30`.
- **Two running jumps:**
  - `took_off jump vy 8.51 at x 57.50` → `landed light 10.74 m/s at x 59.90`;
  - `took_off jump vy 8.51 at x 63.62` → `landed light 10.74 m/s at x 66.02`.
  - That is 2.40 m across each, all light landings.
- **Snapping between poses:** I cannot judge motion from single frames. The in-air frame shows a proper tuck, not
  a held standing pose.
- **Dust at take-off and landing:** not visible in my frames. **Not judged.**
- **The `Lambalar` line:** present from the start; its clock starts at the strike (0:02 two seconds after it).

`Hisset.bat A` (zone 1): the start still only. **Not driven:** the running jump over the first gap (1.9 m, after the
1.2 m ledge). Reaching it means climbing the garden steps and the ledge first, which cannot be steered blind with
timed key holds. Replay A's marks `sec5_gap_fall` and `sec8_gap_jump` passing are the evidence for that gap.

Esc quit every run; nothing is left running.
