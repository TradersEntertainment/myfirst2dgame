# Round M, the items that need the screen (2026-11-29, about 11:47)

**Sahip için (Türkçe):**
1. Yeni zip (`Gundondu_0.1.0_60f899a.zip`) temiz bir klasörden açıldı: 3 saniyede oyun, zıplama, vuruş ve **sırıkla atlama** (koşarken S+J) çalıştı, Esc ile kapandı. Deneme klasörü sonra silindi.
2. Kare hızı ve dört el resmi yapılamadı: oyun penceresi o sırada daha yükleniyordu (siyah ekran ve Unreal'ın açılış resmi).
3. **Özür:** bu sırada çektiğim dört ekran resminde senin tarayıcı pencerelerin göründü. Onları hemen sildim; hiçbir yere gönderilmedi, git'e girmedi. Tuşlarım senin programlarına gitmedi, yalnızca oyunun yükleme penceresine gitti.

**Changed:** nothing committed except this file and four stills of the game. No configuration, facts, data or code
file.

## How it started

- The idle waiter exited 0. A single guarded script then read **656 s** of idle.
- **This time the script treated input as foreign only when it was newer than its own last key.** That avoids
  round S's false alarm, where my own keys reset the idle timer.
- **Rule 1** (the foreground window belongs to the game's process) was checked before every key.
- Every start had `-nosound`.

## (1) The new zip's first start, with one vault: done

- **Start:** `Gundondu_0.1.0_60f899a.zip` extracted fresh to `C:\Users\Public\Masaüstü\Oyun Deneme M\` (79 files),
  `Sunturn.exe -nosound`. The window came up full screen after **3 s**.
- **`zip_start.jpg`:** zone 2 at dusk, the stone strip, the new body, the cream lamp line.
- **Space and J:** the record has `in 1 0 Jj` with `took_off` / `landed`, then `in 1 0 Ss` with
  `contact port pole_takes_copy`.
- **The vault**, D held for 2 s, then S+J while running:
  - the record has `in 1 1 dSs`, then `sev 1802 vault_plant`, `sev 1825 vault_tick`, `sev 1837 vault_release` with
    `ev 1837 took_off 3`, then `ev 1908 landed 2`, `ev 1908 rolled`, `ev 1946 roll_ended`;
  - **so she planted, vaulted, landed and rolled out.**
  - **Pictures:**
    - `zip_vault_a.jpg`: she is in the air past the post, pole across her, legs forward;
    - `zip_vault_b.jpg`;
    - `zip_vault_after.jpg`: after the landing.
- **Esc:** quit (`exited after Esc: True`).
- **The test folder** was deleted after the game had exited (`Test-Path` → False). A first delete command was
  refused by my permission rules, because a regex in the same command was read as a path. The delete alone then ran.

## (2) F1 and (3) F1's breath line, and the four hand stills: NOT done

- **What happened:** the script started the editor's game (`-fullscreen -nosound`) and waited 14 s. **The engine was
  still loading:** Unreal's splash window was on the screen, then a black full-screen window.
- **Where the keys went:** the splash and loading windows belong to the game's own process, so rule 1's check passed
  and the keys (F1, Space, J, D, A) went to them. **No key reached any of the owner's programs.**
- **What I captured:** the stills captured the **owner's desktop**, his browser windows behind the small splash,
  in four pictures (the three F1 pictures and the first standing one). The rest show only black and the splash.
  - **I deleted all of them at once.**
  - **None was committed, pushed or shown anywhere.**
  - Their content is not described here.
- **Nothing of (2) and (3) was measured.**
- **For next time:** wait for the game's own first frame, not just for its process's window. Round M's screen script
  should check that the captured picture is the game (for example, the HUD's dark top band) before the first key and
  the first kept still.

Nothing is running.
