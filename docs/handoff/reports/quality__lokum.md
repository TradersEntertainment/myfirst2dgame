# Paket lokum, 1. aşama: kapanış raporu (2026-11-28)

**Türkçe özet**
1. 1. aşama **bitmedi**, ve tasarım gereği burada bitemez. B8 eldeki tek panoda (yanlış türdeki deneme modeli) kalıyor. Kör izleyici çalıştırılmadı (bu oturumun ajan başlatma aracı yok). PC turu da henüz yapılmadı (0 kredi).
2. İnceleyicinin 13 bulgusundan 12'si düzeltildi, 1'i (kapılar) açık kaldı:
   - kapak artık sağa bakıyor, fenerin kapısı Lale'ye ve kameraya dönük
   - fenerin nasıl söküleceği, taşınacağı ve mumunun nasıl değiştirileceği yazıldı
   - üretim tarifleri kendi negatifleriyle çelişmiyor
   - renk ölçeri depoda
   - kabuk zemin rengi kontrast kuralını geçiyor
   - kanon çelişkileri listelendi
   - ölçek çizimi düzeltildi
   - fener camı ölçeri eklendi
3. Yeni bir kapak blokaj karesi çizildi ve gerçek bir sorun buldu: Lale'nin diz çöküş pozunda kibrit, fenerin tepesinden 0,36 m yukarıda kalıyor. Fitil 0,27 m'de; bu boyda poz feneri yakamıyor. Karar yönetmende (LOKUM.md §11.8).
4. Gönderilecek dosya: `docs/handoff/briefs/lokum_pc_round.md`. Kör izleyici testini yönetmen yürütür: `previews/character/lokum/BLIND_PROTOCOL.md`.
5. Sıradaki adım: PC turu → her sonuç için pano → beş kör izleyici → kazanan → koddan koşum, cam, zil, çentik. Ardından 2. aşama: iskelet ve yürüyüş.

## Bu turda neler oldu
**Adımların büyüklüğü**
- Masa başı düzeltmeler: orta.
- Araçlar: küçük ile orta arası.
- Bir render turu: kapak karesi, 1080p ve 3×, 24/48 spp. `nice -n 10` ile, iki iş parçacığında, makine doluyken yaklaşık 7 dakika sürdü.

Ardımda çalışan hiçbir süreç bırakmadım.

## Neler var, nerede
**Tasarım belgeleri**
- `docs/design/character/LOKUM.md`: v1.1. Kapak bölümü, §3.1, §3.2, §4.1, §4.2, §4.4, §8.4, §8.5 ve §10 düzeltildi. §11'e üç yeni madde eklendi: 6 kesinleştirildi, 7 ve 8 yeni.
- `docs/design/character/LOKUM_TR.md`: sahibin yarım sayfası. Fenerin sökülmesi, mumun değiştirilmesi, kapağın hangi yöne baktığı ve alevin yüksekliği eklendi.

**Ölçek çizimi**
- `previews/character/lokum/olcek_cizimi.png` yeniden çizildi:
  - ön ve arka görünüşte ayaklar artık simetrik
  - gözler başın yan kenarlarında
  - 1:10 ikili çizimde kaplumbağa artık kutu değil: bacaklar üstünde bir kubbe, başı ve feneriyle
  - Türkçe yazılarda ondalık ayırıcı virgül

Resmi açıp baktım.

**Üretim seti**
- `pipeline/_explore/lokum/make_round1_json.py` → `lokum_round1.json` yeniden üretildi.
- Tarif uzunlukları: a 965, b 955, c 1014, fener 651 karakter; hepsi ≤ 1024.

**Ölçüm araçları**
- `pipeline/_explore/lokum/measure_standin.py`: yeni `b8_9_chroma` geçişi. Taban renk dokusunda OKLCh ile C > 0,065 olan dokselin oranını, medyan L ve C'yi hesaplıyor.
  - Deneme modelleri bu araçla yeniden ölçüldü; sonuçlar `standin_cmn_tortoise.json` ve `standin_cmn_lokum_lantern.json` içinde.
- `pipeline/_explore/lokum/lokum_board.py`:
  - `pane_meter` eklendi (LOKUM §4.4). Her gece karesinin sonucu `board.json` içine yazılıyor.
  - `--meter-only`: mevcut kareleri yeniden render etmeden ölçer.
  - `--only cover`: kapak blokaj karesi.
- `pipeline/_explore/lokum/compose_board.py`:
  - Türkçe alt yazı düzeltildi: "%84'ü", ondalıkta virgül.
  - Kapak için yeni bir satır eklendi.
  - Yeni "OPEN" (açık) durumu eklendi.

**Pano**
- `previews/character/lokum/standin_tripo3/board.jpg` yeniden dizildi.
- Yeni parçalar:
  - `parts/cover_night_full.jpg`
  - `parts/cover_night_3x.jpg`
- Panoya ve iki kapak karesine baktım.

**Kör izleyici protokolü**
- `previews/character/lokum/BLIND_PROTOCOL.md`: yönetmen için. Tarafsız kopyalar, beş izleyici, sorular kelimesi kelimesine, puanlama, sonuçların yazılacağı yer.

**Diğer**
- `pipeline/_explore/lokum/standin_b8.json`: yeni sayılar ve iki açık satır: B8.13 ve B10.
- `pipeline/_explore/lokum/README.md`: güncellendi.

## "Bitti" sayılma koşulları (1. aşama): hangisi tutuyor, nasıl denetlendi
| Koşul | Durum | Nasıl denetlendi |
|---|---|---|
| Panoda B8 geçmeli | **Tutmuyor** | Deneme modeli (yanlış tür) şu sonucu veriyor: 7 FAIL, 1 PASS, 3 belirsiz (?), 1 N/A, 1 OPEN. Panodaki tablo ile `standin_b8.json` sayıldı. Bu, aday modelde değil ancak 1. tur sonuçlarında denenebilir. |
| Oyun boyunda gece ve gündüz 5 kör izleyiciden ≥ 4'ü "kaplumbağa" demeli | **Ölçülmedi** | Ajan aracı yok. Protokol ve tarafsız kopyalar için kaynak resimler hazır. |
| Fenerin sabit parçaları B11'i geçmeli | **Tutmuyor** | Deneme feneri: taban renk dokusunun medyanı L 0,685, C 0,096; dokselin %70'i C 0,065'in üstünde; pürüzlülük medyanı 0,36 (`measure_standin.py`). Ayrı cam malzemesi yok. Gece camları: maks. L 0,998, kutunun içinde 38 kırpılmış piksel (`pane_meter`). |
| Masa başı teslimler | **Tutuyor** | Referans sayfası, LOKUM.md, ölçek çizimi, tarifler, PC brifi, pano ve Türkçe yarım sayfa mevcut. İnceleyicinin kendisi de §1'i ve paleti doğruladı. |

Q07'nin 1. aşaması, yönetmenin kör izleyici testi ve PC turunun kazananı gelene kadar **bitmiş sayılmamalı**.

## Bulgular, tek tek
1. **(breaks) Kapılar geçilmedi.** **Kabul**, ama burada kapatılamaz: PC turu ve kör izleyiciler bu oturumun yapabileceği işler değil. Gönderilecek dosya hazır, protokol yazıldı (`BLIND_PROTOCOL.md`). Pano bu satırları FAIL ve OPEN olarak dürüstçe gösteriyor.
2. **(wrong) Kapak sola bakarsa kapı ters tarafta kalıyor.** **Düzeltildi.** Kapak sağa bakıyor, kapı sağ yanında, yani Lale'ye ve kameraya dönük. Çentik kapakta görünmüyor: bulunur, gösterilmez. Sonucu §11.6'da yazılı.
3. **(weak) Fenerin sökülmesi, taşınması ve mum değişimi tasarlanmamıştı.** **Düzeltildi** (§4.1, §4.2):
   - Fener iki küçük pirinç tokayla çanağa bağlı; tokalar çözülünce halkasından tutulup tek başına taşınıyor.
   - Hayvan asla fenerinden kaldırılmıyor; kaldırılması gerekirse iki elle, köprü hizasından tutuluyor.
   - Mum bir yuvaya geçiyor: eskisi bıçak ucuyla sökülüyor, yenisi kapıdan sokuluyor.
   - Mum damlalarının nasıl oluştuğu da buna göre yeniden yazıldı.
4. **(weak) Tarifler kendi negatifleriyle çelişiyordu.** **Düzeltildi.**
   - Negatifteki "standing up" yerine "standing upright on hind legs, bipedal" yazıldı.
   - b tarifinde "spur-thighed" çıkarıldı; yalnız *Testudo graeca* kaldı.
   - c tarifinde "spur" yerine "tubercle" yazıldı.
   - Fener için ayrı bir negatif kullanılıyor: "base, pedestal" yok, onun yerine "stand, plinth, display stand"; kuyruk "no stand" ile bitiyor.
   - Denetlendi: hiçbir tarifte "spur" yok, hiçbir negatifte "standing up" yok, fener negatifinde "base" yok. İsim taramasında tariflerde ve negatiflerde 0 isabet.
5. **(weak) B8.9 renk ölçümü depodaki araçlarla tekrarlanamıyordu.** **Düzeltildi.** `measure_standin.py` artık `b8_9_chroma` hesaplıyor. Deneme modelinde sonuç %28,2; inceleyici %28,1 bulmuştu.
6. **(weak) Kanon çelişkileri devredilmemişti.** **Düzeltildi.** §11.7'ye eklendi: `CHARACTERS.md` 126, 129 ve 145. satırlar, `LALE.md` 2.22 ve 239. satır, her biri yerine yazılacak sözcüklerle. Satır numaraları dosyaya bakılarak doğrulandı.
7. **(weak) Kabuk zemin rengi kontrast kuralını geçmiyordu.** **Düzeltildi.** Zemin `#7C6D50` oldu: L 0,541, C 0,046; arnavut kaldırımının 0,472'sinin +0,069 üstünde (hesaplandı). Kural, öğle karesinde ışık alan tepeyi de ölçecek biçimde yeniden yazıldı; bu ölçüm 1. tur kazananında yapılacak.
8. **(weak) İkilinin kompozisyon testi yoktu.** **Düzeltildi.** `--only cover` eklendi: gece, 1080p ve 3×. Render edildi, bakıldı, panoya kondu. Bulduğu şey §10.6 ve §11.8'de: kibrit fenerin 0,36 m yukarısında; diz pozu taslak modelde tutmuyor; oyun kamerasında, yalnız kibrit ışığında kaplumbağa koyu bir yumru. Kör okuması G2'nin parçası.
9. **(polish) Ön ve arka görünüşte bacaklar ince bir şerit gibi çiziliyordu, gözler öne bakıyordu.** **Düzeltildi.** Ayaklar simetrik, gözler yanlarda. Yeniden çizildi ve bakıldı.
10. **(polish) Sayım hatası.** **Düzeltildi.** §10 artık şöyle: kaplumbağa için 7 FAIL, 1 PASS, 3 belirsiz, 1 N/A, 1 OPEN; fener sabit B11'in iki satırını da geçemiyor; B10 açık.
11. **(polish) Açıklık iki farklı sayıyla verilmişti.** **Düzeltildi.** Her yerde 0,038 m (`shell_numbers.py` yeniden çalıştırıldı).
12. **(polish) Türkçe yazım.** **Düzeltildi.** "%84'ü" ve ondalıkta virgül kullanılıyor. Pano yeniden dizildi ve bakıldı.
13. **(polish) Gece cam üst sınırı ölçülmemişti.** **Düzeltildi.** `pane_meter` deneme modelinin gece karesinde şunu buldu: maks. L 0,998, kutunun içinde 38 kırpılmış piksel, taşma 0 px. Bu §4.4'te başarısız. (Öğle karesinde parlak pirinç de kırpılıyor: 40 piksel, 7 px taşma; bu bilgi amaçlı.)

## Doğrulanmamış olanlar
- Kör okuma: B8.13 ve B10, kapak karesi dahil.
- Herhangi bir 1. tur modeli.
- Öğle karesinde ışık alan tepenin kontrastı.
- Yeni gece kuralları (§4.4) gerçek bir camla.
- Kapak blokajı Lale'nin gerçek modeliyle değil, taslak modelle ve tutmayan bir pozla yapıldı. Yalnızca yükseklik ve yerleşim için geçerli.
- §1.3'teki mevsim bilgileri; bunları kasabada kaplumbağa beslemiş biri okumalı.

## Bu paketin sıradaki aşaması
**1. aşamanın kalanı**
1. PC turu.
2. Her sonuç için `measure_standin.py`, `shell_numbers.py`, ardından `lokum_board.py --only turn,close,lantern,world,cover` ve `compose_board.py`.
3. Seçim önce şekil satırlarına göre: B8.3, B8.1, B8.6, B8.7.
4. Kazanan ve deneme modeli üzerinde `BLIND_PROTOCOL.md`.
5. Kodla yapılacaklar: koşum, tokalı çanak, ayrı cam (bir yeni cam), mum yuvası, menteşeli halka, zil, çentik, yosun, yeniden renklendirme.
6. Kazanan modelde `pane_meter` ve öğle kontrastı.

**2. aşama**
Dört ayaklı iskelet (`lokum_rig.py`), yürüyüş verisi ve hız notu (0,3 / 0,45 / 0,6 m/s şeritleri), klipler.

## Gönderilecek PC turu brifleri
- **Gönder:** `docs/handoff/briefs/lokum_pc_round.md`. Bu turda değişmedi; bağlı olduğu `lokum_round1.json` güncellendi, o da depoda.
- **Beklenen maliyet:** 4 metinden modele çağrısı; en fazla 3 yeniden deneme; iskelet yok; MCP gerektirirse GLB dışa aktarma çağrıları. Hepsi HANDOFF §2d'deki onay kapsamında.
- **Push edilerek geri gelmesi gerekenler,** `pipeline/_explore/lokum/round1/` altında:
  - `trt_r1_a`, `trt_r1_b`, `trt_r1_c`, `lan_r1_body` için ayrı klasörler; her birinde `model.glb` ve `model_preview.webp`, varsa `model_retry.*`
  - `manifest.json`
  - `REPORT.md`: ilk satırı Türkçe olacak ve işlem sayısıyla Studio'da bakılacak zaman aralığını verecek.
- **Yönetmenin ayrıca yapacağı iş:** kör izleyicileri `previews/character/lokum/BLIND_PROTOCOL.md`'ye göre şimdi deneme modeli üzerinde (karşılaştırma tabanı), sonra kazanan üzerinde çalıştırmak.
