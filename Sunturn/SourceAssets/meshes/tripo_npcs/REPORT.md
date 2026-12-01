# Kasabalılar turu (NPC) — 1 Aralık 2026 / The townspeople round

## Türkçe

**Ne yapıldı.** Her ülkeye bir kasabalı. Beşi de Tripo ile üretildi:
- Studio aracıyla, ayarlar `HD v3.1`, 2K PBR, `delight`.
- Çağrılar tek tek gönderildi; aynı anda iki çağrı hiç gitmedi.
- **5 ücretli çağrı** yapıldı (izin verilen en fazla 10). Hepsi ilk denemede tuttu, yedek çağrı gerekmedi.
- Kredi bakiyesi Studio aracından okunamıyor. Kullanılan kredi Tripo hesabından görülebilir.

| Kimlik | Kişi | Boy | Üçgen (LOD0) | Bölümdeki yeri (x) |
|---|---|---|---|---|
| `pk_npc_ege` | Rahmi Usta · Fırıncı (unlu önlük, Ege hırkası, pirinç fener) | 1,72 m | 116.774 | I Saatli, 61,6 |
| `pk_npc_kap` | Hıdır · Baloncu (eski deri pilot ceketi, belde eldiven, atkı) | 1,68 m | 115.868 | II Kapadokya, 52,6 |
| `pk_npc_jpn` | Shōkei · Rahibe (çivit/krem cüppe, tütsü kutusu) | 1,60 m | 117.230 | III Kyoto, 55,4 |
| `pk_npc_prg` | Marenka · Komşu (kışlık yün palto, atkı, fincan) | 1,62 m | 118.810 | IV Prag, 55,0 |
| `pk_npc_kzy` | Signe · Fenerci (sarı/lacivert muşamba, yün bere, pirinç mercek) | 1,74 m | 116.072 | V Kuzey, 55,0 |

**Yol.** Üretilen her parça kod hattından geçirildi:
1. `_tools/fetch_raw.ps1` ham GLB'yi indirir. Önce `.part` dosyasına yazar, glTF imzasını ve uzunluğu denetler, var olan dosyanın üstüne yazmaz.
2. `_tools/fit_npc.py` parçayı oturtur:
   - boyu ölçekler, ayakları sıfıra indirir, 90° döndürür;
   - normalleri korur ve geri okuyarak denetler (sapma en çok 0,07°);
   - malzemeye `M_<id>_tripo` adını verir.
3. `_tools/import_tripo_npcs.py` parçayı Unreal'e alır:
   - sessiz çalışır (`_tools/ue_silent.ps1 -Mode import`);
   - hedef `/Game/Sunturn/Gen/TripoNpcs/<id>`;
   - Nanite ve çarpışma kapalı;
   - LOD0 üçgen sayısını GLB ile karşılaştırır.
4. `_tools/use_npcs.py`:
   - `--record` içe aktarılan kayıtları `manifest.json`'a yazar;
   - `--check` oyunun listesini (`gen_manifest.json`) denetler;
   - argümansız çalıştırılınca eksik kayıtları geri yazar.

**Oyunda** (`Source/Sunturn/Shell/SunturnProbeNpcs.cpp`):
- Kasabalı yürüyüş yolunun arka kenarında durur (z = 0,85 m). Hafifçe nefes alır, üstünde yumuşak sıcak bir dolgu ışığı vardır. Lale yaklaşınca ona doğru biraz döner.
- Lale 2,2 m yakına gelince "[E] Konuş" etiketi çıkar.
- E, ekranın altında sinematik bir konuşma kutusu açar:
  - bölüm uyanmadan önce 3 replik, uyandıktan sonra 2 teşekkür repliği;
  - Türkçe ve İngilizce, dil Ayarlar'dan canlı değişir;
  - E, Enter veya Boşluk sonraki repliğe geçer; Esc kapatır.
- Konuşma açıkken oyun bir menüdeki gibi bekler. Hiçbir kurala, kayda ya da tekrar oynatmaya dokunmaz.

**Doğrulandı.** Sessiz Lumen görüntüleri 1600×900, `-SunturnShot=4`. Üçüne de bakıldı:
- I Saatli: Rahmi Usta ve "[E] Konuş" etiketi;
- I Saatli: konuşma kutusu İngilizce açık;
- III Kyoto: Shōkei, konuşma kutusu Türkçe açık ("ō" harfi yazı tipinde var, düzgün çiziliyor).

**Doğrulanmadı.**
- II, IV ve V'teki üç kasabalının oyun içi görüntüsüne ayrıca bakılmadı. Önizlemeleri ve oturtma raporları temizdi; içe aktarım beşini de doğruladı.
- Teşekkür replikleri ekranda görülmedi (bölümün bitmesini gerektiriyor).

**Dikkat.** Editör normal açılırsa (`SUNTURN_SETUP_DISABLE=1` olmadan) oyunun listesi baştan yazılır ve kasabalıların kayıtları düşebilir. O zaman `python -I _tools/use_npcs.py` çalıştırılır. `Paketle.bat` artık bu denetimi (ve kahraman bina denetimini) pişirmeden önce kendisi yapıyor; sorun varsa durup düzeltme komutunu gösteriyor.

## English

Five townspeople, one per country, were generated with Tripo through the Studio tool (`HD v3.1`, 2K PBR, `delight`).
- Five paid calls of the ten allowed, sent one at a time, all usable at the first try.
- They were fitted by `fit_npc.py`: scale, feet at the origin, a 90° turn, normals read back.
- They were imported silently to `/Game/Sunturn/Gen/TripoNpcs/<id>` with Nanite and collision off, and the LOD0 triangles were checked against the GLB.
- Their manifest entries are kept by `use_npcs.py` (`--record`, `--check`, and a fix when run without arguments).

In the game (`SunturnProbeNpcs.cpp`):
- Each townsperson stands at the back edge of the walkway, breathing, with a warm fill light, and turns a little toward Lale.
- "[E] Talk" opens a bottom dialogue box, Turkish and English: three lines before the chapter wakes, two thank-you lines after.

**Verified.** Silent Lumen stills of chapters I and III: the talk badge, and the box open in English and in Turkish.

**Not checked on screen.**
- The in-game stills of chapters II, IV and V.
- The thank-you lines.

`Paketle.bat` now refuses to package when a townsperson or a hero building is missing from `gen_manifest.json`.
