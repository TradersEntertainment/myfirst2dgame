# Round S, the items that need the screen (2026-11-29, about 09:55)

**Sahip için (Türkçe):**
1. Yeni zip (`Gundondu_0.1.0_7888767.zip`) temiz bir klasörden ilk kez açıldı: oyun 2 saniyede açıldı, akşam sokağı, taş duvar ve yeni beden göründü; zıplama ve vuruş çalıştı, Esc ile kapandı.
2. Deneme klasörü sonra silindi; geride bir şey kalmadı.
3. Kare hızı ve elle çekilecek dört resim bu sefer yapılmadı: bilgisayarda yeniden hareket görünce durdum.

**Changed:** nothing committed except this file and two stills. No configuration, facts, data or code file.

## How it started

- The idle waiter exited 0 when the PC had been idle for ten minutes.
- The guarded session script re-read the idle time: **648 s**.
- The guard checked before every key that the foreground window belonged to the game's process.
- Every start had `-nosound`.

## (b) The zip's first start: done, clean

The zip: **`Gundondu_0.1.0_7888767.zip`**, the round S2 one.

- **Extraction:** a fresh folder, `C:\Users\Public\Masaüstü\Oyun Deneme S2\` (78 files), with Explorer's zip engine.
- **Start:** `Sunturn.exe -nosound`.
- **The window** appeared after **2 s**, full screen, with the game in front.
- **`zip_start.jpg`:** zone 2 at dusk, with:
  - the street;
  - **the strip's stone wall**;
  - **the new body**, crouching in an idle act beside post 1;
  - "Lambalar 2 / 6 · Lamps 2 / 6" in cream.
  - NVIDIA's own overlay notice sits at the top right (the driver's, not the game's).
- **Keys:** Space, then J (`zip_after.jpg`: her pole lit, the clock running "0:01"), then Esc. The game exited
  (`exited after Esc: True`).
- **The session record:** `in 1 0 Jj`, then `ev 1148 took_off`, `ev 1201 landed`, then `in 1 0 Ss`.
- **The test folder was deleted after the game had exited** (`Test-Path` → False).

## (c) F1 and (d) the four hand stills: not done

When the guarded session started for (c), the idle time read **11 s**.
- Windows counts my own simulated keys as input too, and my last key (Esc) was well over 11 s earlier. So I could
  not rule out that the owner was back.
- I started nothing, sent no key, and stopped.
- Not done: F1 at x 54, the four hand stills and their eye checks (breathing, planted feet in turns, the pole with
  the stride).
- A later idle window can take them; my script for it is `.render-scratch\screen_session.ps1` (`f1`, `hand`).

Nothing is running.
