# PC round M0a: the archive copy, the toolchain report, the licence pages

Brief: `docs/handoff/briefs/m0a_archive_pc_round.md`, with the director's change: the copy goes to a **local D:
folder, not OneDrive** (the owner has not been asked about a cloud copy). No build, no editor, no cook.

**Sahibine (Türkçe):**
- Yalnızca bu bilgisayarda duran 12 ücretli dosya artık `D:\Gundondu_Arsiv\2026-11-28\_explore\` klasöründe
  de var.
- Lisans sayfaları otomatik tarayıcıya "bot musunuz" sayfası gösterdi. Lütfen dört sayfayı kendi
  tarayıcınızda açıp Yazdır → PDF olarak kaydedin (adresler §2'de).
- `docs\legal\terms\` içindeki `2026-11-28_*.pdf` dört dosyayı da silin: içlerinde yalnızca o doğrulama sayfası
  ve IP adresiniz var. Benim silme komutum izin sisteminde engellendi; dosyalar git'e de eklenmiyor.

## §0 The archive copy (done first, before the links expire around 20:30 UTC today)

**Destination:** `D:\Gundondu_Arsiv\2026-11-28\_explore\`, a copy of the whole `C:\Sunturn\pipeline\_explore\`.
It is local, outside the repository, and not in a cloud folder. D: had 236.9 GB free.

| run | when | dirs | files | bytes |
|---|---|---|---|---|
| 1 (`robocopy … /E`) | 2026-11-28 ~00:53 UTC | 64 copied | **256 copied** | **411.24 MB** |
| 2 (the same command: adds what Lale round 2 created since) | ~01:27 UTC | 6 copied, 64 skipped | 58 copied, 241 skipped | 166.83 MB copied, 411.05 MB skipped |

- robocopy reported no failures and no mismatches; its exit code 1 means "files copied". The archive now holds
  299 files, 577.9 MB.
- Nothing in the repository was moved or deleted, and nothing from `_big/` is committed.

**`D:\Gundondu_Arsiv\2026-11-28\_explore\lale_round1\_big\`: 12 files**, sizes identical to the source:

```
lale_r1_a_model.glb               8.659.276
lale_r1_a_rigged.glb              8.768.636
lale_r1_c_model.glb               8.621.584
lale_r1_c_rigged.glb              8.736.792
lale_r1_d_model.glb               8.664.660
lale_r1_d_rigged.glb              8.777.216
lale_r1_e_model.glb               8.744.776
lale_r1_e_rigged.glb              8.858.124
lale_r1_g_model.glb               8.531.196
lale_r1_g_rigged.glb              8.645.400
pole_full_test_model.glb         10.693.064
pole_head_b_kandil_model.glb      9.493.172
```

Round 2's two `_big` files (`lale_r2_h2_model.glb`, `lale_r2_h2_rigged.glb`) are in
`…\_explore\lale_round2\_big\` of the same copy.

## §1 Toolchain report: `toolchain_reported.json`

```json
{
  "ue_version": "5.8.4",
  "ue_changelist": "58902052",
  "ue_install_dir": "D:\\Epic Games\\UE_5.8",
  "ue_auto_update": "off",
  "msvc_toolset": "14.44.35207",
  "visual_studio": "17.14.45",
  "windows_sdk": "10.0.22621.0",
  "gpu_driver": "610.88",
  "reported_by": "PC helper, round M0a",
  "reported_at": "2026-11-28T01:31:05Z"
}
```

| key | source |
|---|---|
| `ue_version`, `ue_changelist` | `D:\Epic Games\UE_5.8\Engine\Build\Build.version`: `"MajorVersion": 5, "MinorVersion": 8, "PatchVersion": 4, "Changelist": 58902052` (`"CompatibleChangelist": 55116800`, `"BranchName": "++UE5+Release-5.8"`). The launcher's install manifest agrees: `AppVersion=5.8.4-58902052+++UE5+Release-5.8-Windows`. |
| `ue_install_dir` | the same manifest: `InstallLocation=D:\Epic Games\UE_5.8` |
| `ue_auto_update` | `%LOCALAPPDATA%\EpicGamesLauncher\Saved\Config\WindowsEditor\GameUserSettings.ini`, line 25: `ue:18b3b415bc434c5b974f50488360ca31:UE_5.8_AutoUpdate=False`. This is **read from the settings file, not confirmed in the launcher UI**. The file is in `…\Config\WindowsEditor\`; the brief's `…\Config\Windows\` does not exist on this PC. |
| `msvc_toolset`, `windows_sdk` | `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`, line 83 (the same line is in `docs/handoff/pc_runs/2026-11-27/core9/SunturnBuild.log:29`): `Using Visual Studio 14.44.35230 toolchain (C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.44.35207) and Windows 10.0.22621.0 SDK (C:\Program Files (x86)\Windows Kits\10).` |
| `visual_studio` | `vswhere.exe -all -property catalog_productDisplayVersion`: **17.14.45** for Visual Studio Community 2022, the one UBT uses. **Visual Studio Community 2026 (18.12.1) is also installed**; UBT did not pick it. |
| `gpu_driver` | `nvidia-smi --query-gpu=driver_version`: 610.88 |

## §2 Licence pages: refused, the owner must save them

I tried the four pages with headless Microsoft Edge (`--print-to-pdf`, 20 s for the scripts). **All four served a
bot-protection challenge, not the document:**
- `www.unrealengine.com`: "Bir dakika lütfen… Son Bir Adım Daha… Enable JavaScript and cookies to continue";
- `www.tripo3d.ai`: "Güvenlik doğrulaması yapılıyor… Bu web sitesi, kötü niyetli botlara karşı korunmak için bir
  güvenlik hizmeti kullanıyor".

I did not try to get past the checks.

| page | to save as |
|---|---|
| https://www.unrealengine.com/en-US/eula/unreal | `docs/legal/terms/2026-11-28_unreal_engine_eula.pdf` |
| https://www.unrealengine.com/en-US/faq ("Notice of Distribution") | `docs/legal/terms/2026-11-28_unreal_notice_of_distribution.pdf` |
| https://www.tripo3d.ai/terms | `docs/legal/terms/2026-11-28_tripo_terms_of_service.pdf` |
| https://www.tripo3d.ai/help/privacy-policy/can-i-use-models-commercially | `docs/legal/terms/2026-11-28_tripo_help_commercial.pdf` |

**For the owner:** open each address in your own browser, then Print → Save as PDF under the name in the right
column.

**The four files saved by the attempt are challenge pages.** They contain only that page, a session number and
the owner's public IP address.
- My command to delete them (and the page dumps in my temp folder) was **blocked by the permission system**
  ("Remove-Item on system path 'C:\Sunturn' is blocked"), so they are still in `docs\legal\terms\`.
- I added `docs/legal/terms/2026-11-28_*.pdf` to the local `.git/info/exclude`, so git does not see them and they
  cannot be committed.
- **The owner should delete them** before saving the real pages under the same names, and remove that exclude line
  afterwards. Until then, the real PDFs would be hidden from git too.

**"Last updated" lines:** none could be read, because no page served its document.

## State

- Committed: this folder only.
- No build ran and the editor stayed closed.
