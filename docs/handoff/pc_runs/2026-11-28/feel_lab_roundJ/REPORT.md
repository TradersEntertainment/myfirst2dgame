# Feel lab round J, first half (the new jump): PC report, 2026-11-28

**Sahip için (Türkçe):**
1. **Evet: `Sunturn\Hisset.bat` artık YENİ zıplamayı açıyor.** Derleme bitti, bilgisayar hazır; çift tıklayıp deneyebilirsin. Kol varsa önce tak.
2. Durarak zıplama ve koşarak zıplama yeni sayılarla çalışıyor. Vuruş (J) da çalışıyor. Bütün kayıtlı denemeler birebir tuttu.
3. Arkadaşlara gidecek yeni zip bu turda yapılmadı. Yönetmen ikinci parçayı bitirince bir kez yapılacak. Eski zip'i gönderme.

**Changed in this round:** nothing on the PC. No code, configuration, facts or data file was changed. The pull at HEAD
`c537fe7` brought `feel.json`, both replay records, `Core/st_feel.h` and comments in `st_feel_lab.*` and
`SunturnPlayerController.cpp`.

## Build

`Build.bat SunturnEditor Win64 Development`: **Result: Succeeded, 0 errors, 0 warnings**, 24 s, 15 compiles.

## Replays (logs: `*_log.txt`)

| run | loaded | marks | events | final digest | keys |
|---|---|---|---|---|---|
| (a) A, no keys | 5174 steps, 17 marks, 130 events, 5 retunes | 17 OK | 130/130 | `3331b91321eefe32` = expected, **RESULT OK** | — |
| (b) A, keys | the same | 17 OK | 130/130 | `3331b91321eefe32`, **RESULT OK** | no warning; 17 frames waited |
| (c) B, no keys | 4122 steps, 19 marks, 60 events, 0 retunes | 19 OK | 95/95 | `97e4a100e475865a` = expected, **RESULT OK** | — |
| (d) B, keys | the same | 19 OK | 95/95 | `97e4a100e475865a`, **RESULT OK** | no warning; 19 frames waited |
| garden, keys | 2339 updates, 10 marks | 10 OK | 71/71 | `a94078ac4b25c0dc`, **RESULT OK** | 4 frames waited |

Every mark digest matched the brief's list (the logs hold each `replay mark` line).

## `Hisset.bat` by hand

Keys were held with Windows' `keybd_event`; nobody was at the keyboard.

1. **`Hisset.bat A`** (log `hisset_A_log.txt`):
   - **Standing jump**, Space held 0.4 s at the start: `lab 7.40s: took_off jump vy 7.70 at x 30.40 y 0.00` →
     `lab 7.84s: landed light 9.46 m/s at x 30.40 y 0.00`.
   - **Running jump**, D held, Space pressed after 1.5 s: `lab 11.32s: took_off jump vy 7.70 at x 33.38 y 0.00` →
     `lab 11.69s: landed light 5.62 m/s at x 34.20 y 0.60`.
     - That is the top of the first garden step, so she did not get far enough to try the gap.
     - Then `took_off walk_off ... at x 34.23 y 0.60` → `landed light 7.68 m/s at x 34.98 y 0.00`.
   - **Not done:** the jump over the 2.4 m gap. The route there (the garden steps, the 1.2 m ledge, then the gap at
     a run) cannot be steered blind with timed key holds. Replay A's mark `sec8_gap_jump` passing is the evidence
     for that jump.
   - **Apex:** not in the log or the record. The lab logs the take-off speed (`vy 7.70` for both jumps) and the
     landing, not the height reached. So the measured apex of the standing and running jumps is **not in the
     record**.
2. **`Hisset.bat`** (zone 2; log `hisset_B_log.txt`): one J gave
   `lab 7.45s: contact port pole_takes_copy (post_1.port) hour 18:30 at x 54.00 y 1.74`, then
   `kindle pole hour 18:30` and `lab feedback: pattern pole_takes_copy low 0.22 high 0.25`.
3. Esc quit both times. Nothing is left running.

## Two stills

| file | is she visible? does the jump read at 21 m? |
|---|---|
| `a_08_sec8_gap_jump.jpg` | **Visible: yes.** She stands on the high block, the floating platform ahead at the right. **The jump: hard to judge from a still.** The mark is taken while she stands, not in the air. This picture is from run (b): run (a)'s copy was overwritten by run (b)'s, which has the same digests. |
| `c_13_b13_high_bell.jpg` | **Visible: yes.** She stands beside bollard 3, post 5's lamp to her left. The high bell is at the top right, far up, and reads as a dark box on a tall gallows. **The jump: hard to judge from a still**, for the same reason. |
