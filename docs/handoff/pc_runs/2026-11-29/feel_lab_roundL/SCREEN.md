# Round L, section 7 (needs the screen): what was done while the PC was idle (2026-11-29, about 05:25-05:30)

**Sahip için (Türkçe):**
1. Zip'in ilk açılışı bu sefer denenemedi. Benim deneme betiğimdeki bir hata yüzünden yarıda kaldı; zip'te bir sorun görmedim. Sonra bilgisayara geri döndüğün için durdum.
2. Ekranda görünen oyun resmiyle görünmez çekilen resim birebir aynı. Bundan sonra görünmez resimler, görünüşe karar vermek için güvenilir.
3. Bilmen gereken: `%LOCALAPPDATA%\Sunturn\Saved\Crashes\_0000` adında bir çökme kaydı var. Benim yarım bıraktığım deneme klasöründen kaldı; zip'in kendisinden gelmiyor.

**Changed:** nothing committed except this file and one still. No configuration, facts, data or code file.

## How it started

A background waiter polled `GetLastInputInfo` every 30 s. It exited 0 when the PC had been idle for ten minutes. I
re-read the idle time: **641 s**. There is no ffmpeg on the PC, so (e), the recording, was not possible.

## (a) The on-screen / off-screen pair: done, they match

- **The run:** the silent line's switches without `-RenderOffScreen`, in a visible 1920×1080 window, with `-nosound`
  and an automatic capture at 10 s. No keys were sent.
- **The still:** `onscreen_start.jpg`, beside `body_start.jpg` (off-screen, round L).

| patch | off-screen (`body_start.jpg`) | on-screen (`onscreen_start.jpg`) |
|---|---|---|
| P-lane (R, G, B), spread | (27.2, 27.5, 27.6), 0.02 | (27.1, 27.4, 27.6), 0.02 |
| P-wall, spread | (25.9, 26.5, 25.4), 0.04 | (25.9, 26.5, 25.4), 0.04 |
| P-house luminance | 30.6 | 30.6 |

The posts (36.3 / 65.5) and the figure (3.3) are also the same. **Off-screen captures can be trusted for looks.**

## (b) The zip's first start: NOT completed (my errors, then the owner came back)

1. **First attempt:** extracted to `C:\Users\Public\Masaüstü\Oyun Deneme L`, started `Sunturn.exe -nosound`.
   - My screenshot function failed: in PowerShell `$S` and `$s` are one variable, so the path broke.
   - The script ended the game by its process id. **No key had been sent.**
   - The clean-up that followed ran with its errors silenced. It deleted only part of the folder, because the game
     still held files.
2. **Second attempt**, in that half-deleted folder: no game window appeared within 60 s, and no key was sent.
   - A crash report was written: `%USERPROFILE%\AppData\Local\Sunturn\Saved\Crashes\_0000\` (`CrashType Assert`,
     `LowLevelFatalError [File:...\Runtime\Core\Private\Internationalization\ICUInternationalization.cpp] [Line: 161]`,
     which means the engine's ICU data files were missing).
   - **That is the effect of my partial delete, not a fault of the zip.** The earlier rounds' zips started fine from
     a full extraction.
   - The folder was then deleted completely.
3. **Third attempt** (a fresh extraction to `Oyun Deneme L2`): my permission system refused the command before it
   ran, with "Remove-Item on system path '/1000.0' is blocked. This path is protected from removal." It misread part
   of the script as a path. I did not retry the deletion.
4. **Fourth attempt** (the same, without any delete): the idle check at its start read **172 s**. Someone had used
   the PC since, and **I sent no key in any of these runs**. So I **stopped**, as the rule says. Nothing was
   extracted or started.

## (c), (d), (e): not done

- **(c) F1's frame rate, and (d) the four hand stills with the eye checks:** not done, because the owner came back.
- **(e) the recording:** not possible. There is no screen recorder (no ffmpeg) on the PC, and I installed nothing.

## State left behind

- No game or editor is running.
- `C:\Users\Public\Masaüstü\` is empty: both test folders are gone.
- The crash report `_0000` is left in place, under the game's own saved folder.
- The zip `Gundondu_0.1.0_3fa6143.zip` is unchanged.

**For the next screen window, in order:** (b) the zip's first start from a fresh extraction, (c), and (d), with the
clean-up done only after the game has exited.
