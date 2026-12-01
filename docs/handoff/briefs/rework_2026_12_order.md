# The owner's order of 2026-12-01 (verbatim, as he sent it to the director's session)

The director's binding reading of it is `docs/design/REWORK_2026_12.md`; where the two differ, that document says
why. Paths in the order are on the owner's PC (`C:\Sunturn`).

---

# GÜNDOĞDU / SUNTURN — TAM OYNANIŞ, ZORLU MOB & BOSS SAVAŞLARI, İTEM/GELİŞTİRME, LOKUM, KAMERA & BÖLÜM REWORK'Ü

Proje kökü: `C:\Sunturn` (UE5 projesi: `C:\Sunturn\Sunturn\Sunturn.uproject`, Shipping kurulum: `C:\Sunturn\Oyun\Sunturn.exe`).

Oyuncunun gerçek oynanış testinden çıkan çok net geri bildirim:
1. Kamera dar açıda başlıyor, zıplarken zemini göremiyoruz; `W`'ye basınca açılan geniş açı hep kalıcı olmalı.
2. Asâ Lale'nin eline tam oturmuyor; yürüme ve zıplama çok daha keskin hissettirmeli.
3. Mob ve Boss savaşları şu an aşırı sahte ve kolay (katı heykel gibi kayıyorlar, ucuz neon toplar var). **Gerçekten zorlanarak, patern öğrenerek, can/şifa yöneterek kesebileceğimiz tatmin edici mob & boss savaşları** olmalı.
4. **İtem / ekipman geliştirme ve tılsım (charm) sistemi** lazım — ganimet toplayıp güçlenmek, build kurmak şart.
5. **Lokum kaplumbağası** şu an boş duruyor — aktif savaş, platform ve bulmaca ortağı olmalı.
6. **Zaman Dikişi'ni yarıp içine giriyoruz ama içerisi boş** — içeride gerçek oynanabilir alt-bölüm (Anı Zindanı + Mini-Boss) olmalı.
7. **Bölümler çok kısa, düz ve anlamsız** — çok katlı, uzun, dikey, akıcı ve gerçekten eğlenceli aksiyon-platformer bölümleri olmalı.

### Kurallar & Araçlar
- Tüm UE5 import / görsel doğrulama / paketleme işlemleri **sessiz yolda** yapılmalı (`SUNTURN_SETUP_DISABLE=1`, `-WindowStyle Hidden -RenderOffScreen -nosplash -nosound`, sıfır görünür pencere, `SourceAssets/meshes/tripo_npcs/_tools/ue_silent.ps1`).
- `Source/Sunturn/Core/` içine asla Unreal header sokma (`lint_core.py` temiz kalmalı); replay uyumluluğunu bozma.
- Tripo Studio MCP mevcut (~15.000 kredi) ve Blender 5.0 kurulu (`C:\Program Files\Blender Foundation\Blender 5.0\blender.exe`). Eklemli/rig'li düşman/boss, 3D slash/efekt/kapı mesh'leri veya yeni düşman/boss parçaları için ikisini de akıllıca kullan (Tripo'ya her seferinde tek görev gönder; `/Game/Sunturn/Gen/TripoDiorama` ve `r3_e` iskeletini bozma).
- Her fazı derleyip **sessiz Lumen kareleriyle görsel olarak doğrula**, sonunda `Paketle.bat oyna < nul` ile `C:\Sunturn\Oyun\Sunturn.exe` kur ve duman testi yap.

---

## FAZ 1 — KAMERA, EL/ASA KAVRAMASI & HAREKET HİSSİ (TEMEL DÜZELTME)

### 1.1 Kalıcı Geniş Aksiyon Kamerası (`W` Bug'ını Kökten Çöz)
- **Kodda tespit edilen bug:** `Source/Sunturn/Shell/SunturnPlayerController.cpp:539` satırında `W` hem Zıpla hem `Pending.bNavUpPressed` gönderiyor; `Source/Sunturn/Shell/Demo/st_feel_lab.cpp:2076` satırında `else if (keys.nav_up) { zone_cam_ = !zone_cam_; }` kamerayı dar (~11 m) ile geniş (`zone_distance`, 15 m) arasında gidip getiriyor!
- **Yapılacaklar:**
  1. `W` tuşunu kamera toggle'dan tamamen ayır (`bNavUpPressed` sadece menüde gezinmek için çalışsın; oyun içinde `W` asla kamerayı değiştirmesin).
  2. Geniş aksiyon görüş açısını (`15.8–16.5 m` mesafe) **kalıcı varsayılan** yap. Boss arenalarında ve yüksek sıçramalarda kamera yumuşakça `17.5–18.5 m`'ye açılsın.
  3. `st_feel_lab.cpp:3442-3453` dikey kamera ölü bölgesini düzelt: normal zıplamada `cam_y_` hemen yukarı çekilmesin (`+2.3 m` yukarı deadzone + zemin alt %25 bandında çapalı). Zıpladığında **hem Lale hem altındaki zemin hem de yakındaki düşman/platformlar aynı anda net görünmeli**.

### 1.2 Asanın Lale'nin Eline %100 Oturması (`SunturnBody.cpp`)
- `Source/Sunturn/Shell/SunturnBody.cpp` (satır 1030–1185) içindeki asa bağlanma matrisini ve `pk_staff_r3` sap kavrama pivotunu doğrudan sağ el/avuç kemiğine (`RightHand` + parmak kavrama ekseni) sıfır kaymayla kilitle.
- **Idle, Run, Jump ve Strike** pozlarının hepsinde elin sapı gerçekten sardığını `-SunturnMacroHand` yakın çekimle görsel olarak doğrula.

### 1.3 Keskin Yürüme, Zıplama & Kontrol Hissi (Hollow Knight / Celeste Standardı)
- `Content/Sunturn/Data/feel.json`, `st_feel_lab.cpp` ve `SunturnBody.cpp`:
  - **Sıfır kayganlık:** Yerde anında tepkili hızlanma, ağır turn-skid gecikmesini kaldır, tuşu bırakınca tok duruş.
  - **Değişken zıplama & güçlü yerçekimi eğrisi:** Kısa dokunuş = kısa sıçrama, basılı tutma = yüksek yay; zirvede kısa hang-time, inişte tok ve hızlı düşüş (floaty olmasın!).
  - **Coyote Time (~0.11 sn)** + **Jump Buffer (~0.12 sn)** + **Saldırı ve iniş toparlanmasını anında Dash / Zıplama ile iptal (cancel)**.
  - `SunturnBody.cpp` koşu `PlayRate` değerini gerçek yatay hızla (`SpeedX`) 1:1 senkronize et; kalkış/iniş ayak tozu + hafif squash-stretch ekle.

---

## FAZ 2 — GERÇEK, ZORLAYICI MOB & BOSS SAVAŞLARI (ODAK NOKTASI!)

Şu anki savaşlar hem sahte görünüyor (animasyonsuz heykel kayması + ucuz neon toplar) hem de stratejik derinliği yok. Savaş sistemini **Hollow Knight / Dead Cells** kalibresinde yeniden inşa et (`SunturnProbeCombat.cpp` ve gerekirse yeni `SunturnProbeRpg.cpp`):

### 2.1 Keskin 4 Yönlü Yakın Dövüş, Gerçek 3D Slash VFX & Odak Şifası
- **4 Yönlü Hızlı Melee:**
  - `Sol Tık`: Seri **3 vuruşlu kombo** (1. yatay kesme, 2. ters kesme, 3. geniş yüksek hasarlı bitirici).
  - `W + Sol Tık`: **Yukarı Kesme (Up-Slash)** — uçan düşmanları havada kesmek için!
  - Havada `S + Sol Tık`: **Kesin Aşağı Pogo Kesme** (asla Vault/Plant ile çakışmasın; düşman, diken veya fener üstünden sekip çift zıplamayı sıfırlar!).
- **Gerçek 3D Kesme Yayı & Vuruş Ağırlığı:**
  - Blender 5.0 ile ince, kavisli, ucu keskin 3D hilal kesme mesh'i (`pk_slash_arc.glb` -> `/Game/Sunturn/Gen/CombatFx/`) üretip import et. Her saldırıda yönlü, parlak, 120 ms süren 3D hilal kesme yayı dönsün (asa seviyesine göre bakır → altın → güneş beyazı!).
  - Her isabette: Lale'de hafif **geri tepme (recoil)**, düşmanda **gerçek materyal beyaz-altın darbe parlaması + fiziksel savrulma**, yönlü kıvılcım/kül parçacıkları (`DemoMotes`), `55–85 ms` hit-stop, kısa yönlü kamera vuruşu!
  - **Ucuz neon billboard toplarını ve mor lazer çubuklarını TAMAMEN SİL:** Yerine gerçek 3D fiziksel demir arena parmaklıkları, 3D şok dalgası halkaları, yerden kalkan taş/toz bulutları ve net vücut dili koy.
- **Gerçek Can & Odak (Focus) Şifa Ekonomisi:**
  - Oyuncu **5 Maks Can** ile başlar (yükseltmelerle **8 Cana** çıkar) ve savaşlarda gerçekten zorlanıp ölebilir!
  - **Güneş Enerjisi (Odak Barı — 0..100):** Düşmanlara vurdukça (+14), Parry yaptıkça (+35) ve Lokum vurdukça (+10) dolar.
  - **`F` (veya `Sağ Tık` basılı tutma — 0.85 sn Odaklan / Focus):** `33` Güneş Enerjisi harcayarak **+1 Can basar** (Hollow Knight Focus gibi: şifa basarken hareketsiz kalırsın, hasar alırsan bozulur — Boss savaşında ne zaman şifa basacağını seçmek müthiş gerilim yaratır!).
  - **`R` (veya `Sağ Tık` kısa dokunuş — Alev Dalgası / Büyü):** `33` Güneş Enerjisi harcayarak güçlü, zırh delen **Güneş Hilali Dalgası** fırlatır (oyuncu enerjiyi **Şifa mı, Büyü mü?** diye taktiksel yönetir!).
  - Ölünce son yakılan **Fener Checkpoint**'ine dönülür (canlar full, arena sıfırlanır — adil ama gerçek zorluk!).

### 2.2 Eklemli / Animasyonlu ve Taktiksel Zorlu Mob Savaşları
Katı heykel kaymasını tamamen bitir — Blender'da her yaratığı hareketli alt parçalara ayır (`_body`, `_wing_l`, `_wing_r`, `_claw_l`, `_claw_r`, `_head`, `_staff_arm` — veya Boss için Tripo `tripo_rig` + `tripo_animate` kullan!) ve **her mob'a gerçek, oyuncuyu zorlayan davranış yapay zekası** yaz:
1. **Kül Güvesi (Moth — 4–6 HP):** Gerçek 10 Hz kanat çırpar; oyuncu yaklaşınca geri kaçar (backstep), 2'li gruplar halinde farklı açılardan dalar, sönük/yanan fenerlere konup ışığı söndürmeye çalışır ve havadan küçük kül kıvılcımı atar. `W+Tık` Yukarı Kesme veya havada Pogo ile avlarsın!
2. **Pas Çarkı Böceği (Crab — 6–9 HP, Önden Ağır Zırhlı):** Kıskaçlarını şaklatarak ve mekanik zıplayışla yürür. Önüne spam vurursan **zırhtan seker ve anında karşı kıskaç darbesi (counter-slam)** indirir! Yenmenin gerçek yolları: **Dash ile arkasına geçip zayıf sırtına vurmak**, **Lokum `Q` Kabuk Hücumu ile ters çevirmek**, **Yukarıdan Pogo**, ya da **Parry** ile zırhını parçalayıp etrafa pirinç parçaları saçmak!
3. **Duman Kargası (Crow — 5–7 HP):** Kanatlarını açıp yüksekte süzülür, önce 2 siyah kül tüyü (projectile) fırlatır, ardından **hızlı çapraz dalış** yapar! Dalış anında **Parry** yaparsan yere çakılıp 2 sn sersemler (kritik hasar!).
4. **Elit / Kıdemli Mob Varyantları (Bölüm II–V):** Parlak mor-altın zırhlı, daha yüksek canlı (10–14 HP), çift saldırılı elit mob'lar — kesmesi zor ama ölünce büyük **Güneş Kıvılcımı Yağmuru + nadir Zemberek Parçası** düşürürler!
5. **Fiziksel Ganimet Düşüşü:** Ölen her mob etrafa seken **parlayan Güneş Kıvılcımları** fırlatır (Lokum hemen koşup toplar!).

### 2.3 Zorlu, Öğrenmeye Değer, Çok Fazlı & Eklemli Boss Savaşları (Gerçek Düellolar!)
- **Boss Canı, Denge (Poise) Barı & Süre:** Boss'lar 5 saniyede ölmesin — **Bölüm I: 20 HP, Bölüm II: 26 HP, Bölüm III: 32 HP, Bölüm IV: 38 HP, Bölüm V Büyük Final: 50 HP (3 tam faz!)**.
- **Boss Can Barı + Altında Altın Denge (Poise/Stagger) Barı:** Ardışık kombolar, Parry ve Lokum Hücumu Denge barını doldurur; dolunca Boss **2.4 sn diz çöker** ve o pencerede kritik kombo veya güvenli Odak Şifası basabilirsin!
- **Gerçek Vücut Dili & Adil Hitbox:** Duran boss'un şişman dikdörtgenine değince ucuz hasar yeme olayını kaldır; hasar gerçek animasyonlu silah savuruşunda, yere çakılmada ve mermilerde gelir. Boss'un her saldırısının net **hazırlık (anticipation) → aktif darbe → toparlanma (punish window)** ritmi olsun:
  1. **Çift Teber Kombo Kesmesi:** Geri çömelir, fener-teberi kaldırıp 1. yatay kesme + kısa duraklama + 2. ters yukarı kesme yapar (ilkini Dash ile geç, ikincisini Parry yap!).
  2. **Sıçrayıp Zemin Çatlatma:** Yüksek sıçrar, pelerini açılır, yere çakılınca toz + çift yönlü 3D şok dalgası gönderir (Lokum trambolini veya çift zıplamayla atla!).
  3. **Telegraph'lı Atılma Saplaması:** Parlayan saat kafası hızla döner, ok gibi atılır — **Parry'nin en büyük ödülü** (anında yüksek Poise + Odak enerjisi!).
  4. **Yansıtılabilir Gölge Küresi / Dişli Yaylımı (Faz 2+):** Havaya yükselip 3–4 küre/çark fırlatır; zamanında vurursan Boss'a geri çarpıp büyük hasar verir!
  5. **Her Ülkeye Özgün Boss Mekaniği (5 farklı düello!):**
     - **I Saatli:** Klasik Teber & Çan Düellocusu (temel Parry + Dash ritmini öğretir).
     - **II Kapadokya:** Rüzgâr & Sıcak Hava Akımı Boss'u (yerden alev sütunları çıkarır, havada Pogo/Updraft düellosu!).
     - **III Kyoto:** Gölge Kopya & Işınlanma Boss'u (çan sesiyle sahte gölge bırakıp arkadan ışınlanır!).
     - **IV Prag:** Saat Çarkı Mühendisi (arenanın iki yanından dönen pirinç testere çarkları sürer!).
     - **V Kuzey (Büyük Final — 3 Faz!):** Tüm mekaniklerin birleşimi + Faz 3'te kule çanı çalarken hızlanan final fırtınası!

---

## FAZ 3 — TAM İTEM, EKİPMAN GELİŞTİRME & TILSIM (CHARM) SİSTEMİ

Oyuncunun kazandığı ganimetlerle gerçekten güçlendiğini hissetmesi şart (`SunturnProbeRpg.cpp` veya `SunturnProbeCombat.cpp` + `SunturnProgress.json` kalıcı kayıt):

### 3.1 Kaynaklar & Ganimet
- **Güneş Kıvılcımı (Solar Sparks):** Mob'lardan, kırılabilir gölge sandıklarından, gizli odalardan ve platform yaylarından kazanılır.
- **Zemberek Çekirdeği (Mainspring Cores):** Anı Zindanı Mini-Boss'larından ve Ülke Boss'larından düşen nadir altın çekirdekler.

### 3.2 Atölye / Geliştirme Ekranı (Kasabalı NPC `[E]` + Fener Checkpoint / Saat Defteri `U` Sekmesi)
Her ülkedeki Kasabalı NPC artık gerçek **Demirci / Saatçi Atölyesi** açar (bilingual TR/EN temiz panel, ok tuşları + Enter ile anında satın al & kuşan!):
1. **Saat Asası Dövme (Sv.1 → Sv.5):**
   - Her seviye gerçek taban hasarını artırır (`1.0 → 1.4 → 1.9 → 2.5 → 3.2`), 3D kesme yayını genişletir ve asanın alev rengini güçlendirir!
   - Bedel: Kıvılcım + (Sv.3+'da 1 Zemberek Çekirdeği).
2. **Alev Kabı / Can & Odak Yükseltme (Sv.1 → Sv.4):**
   - Maks Canı `5 → 6 → 7 → 8` yapar, Odak Şifasını hızlandırır (`0.85s → 0.60s`).
3. **Lokum Pirinç Kabuğu (Sv.1 → Sv.4):**
   - `Q` Kabuk Hücumu hasarını & zırh kırma gücünü artırır, bekleme süresini kısaltır (`2.8s → 1.5s`), acil kalkan dolumunu hızlandırır.
4. **Kuşanılabilir 6 Özgün Tılsım / Dişli (3 Yuvaya Tak-Çıkar!):**
   - **Hızlı Zemberek:** Saldırı hızı +%25, kombo penceresi genişler.
   - **Ayna Dişlisi:** Parry penceresi genişler; başarılı Parry 2× Odak enerjisi ve yüksek kritik hasar verir.
   - **Kor Pelerini:** Dash bekleme süresi -%30 ve içinden geçtiğin düşmanları yakıp sersemletir.
   - **Ağır Çekiç Çarkı:** Boss Denge (Poise) barını +%45 daha hızlı kırar!
   - **Kıvılcım Mıknatısı:** Düşmanlardan +%40 daha fazla Kıvılcım düşer + Lokum çok uzaktan toplar.
   - **Son Nefes Çanı:** 1–2 cana düşünce asa hasarın +%45 artar ve altın aura yanar!

---

## FAZ 4 — LOKUM KAPLUMBAĞASI ARTIK AKTİF SAVAŞ & PLATFORM ORTAĞI

1. **Canlı Trambolin:** Havadan Lokum'un üstüne basınca Lale'yi yüksek zıplatır (gizli çatılara çıkmak & Boss yer dalgalarından kaçmak için!).
2. **`Q` — Alevli Kabuk Hücumu:** Lokum kabuğuna çekilip alevli dönerek ileri fırlar (`12.5 m/s`): Pas Çarkı Böceği'nin zırhını tek vuruşta parçalar, Boss Denge barına ciddi darbe vurur, yer fenerlerini yakar ve uzak butonlara çarpar!
3. **Ağırlık Plakası Bulmacaları:** Her bölümde pirinç ağırlık plakaları olsun; Lokum'u `Q` ile gönderdiğinde plakanın üstünde oturup gizli kapıyı/köprüyü açık tutsun!
4. **Kıvılcım Toplayıcı & Acil Kalkan:** Düşmanlardan saçılan kıvılcımları koşup toplar; Lale ölümcül darbe alacağında `25 sn`'de bir Altın Kabuk Kalkanı açıp 1 darbeyi engeller!

---

## FAZ 5 — İÇİ DOLU "ANI ZİNDANLARI" (ZAMAN DİKİŞİ ALT-BÖLÜMLERİ) & 3× DAHA UZUN DİKEY BÖLÜMLER

### 5.1 Zaman Dikişini Yarıp Girince Gerçek "Anı Zindanı" (Mini-Dungeon!)
- Evi yarıp (`E`) içeri girdiğinde artık 3 metrelik boş oda değil, **gerçek 50–65 metrelik, çok katlı oynanabilir bir iç bölüm (Anı Zindanı)** açılacak (ayrı collision segmentleri + karanlık-altın saat mekanizması içi atmosferi):
  - Dönen çark platformları + pogo zinciri + Lokum ağırlık plakası kapısı + 2 zorlu mob çatışması + **sonunda o anıyı koruyan özgün Anı Muhafızı Mini-Boss'u**!
  - Mini-Boss'u yenip Anı Çanı'nı çalınca: **1 Zemberek Çekirdeği**, dış dünyadaki **Zaman Köprüsü**, ve **kalıcı bir yeni aksiyon yeteneği** açılır:
    - Ch 1: *Kor Atılması* (düşman içinden yakan Dash)
    - Ch 2: *Güneş Çakılması* (`S + Boşluk` havadan Yere Çakılma şok dalgası + çatlak zemin kırma)
    - Ch 3: *Yankı Kesmesi* (her 3. kombo vuruşunda menzilli dalga)
    - Ch 4: *05:17 Ağır Çekim Parry* (mükemmel Parry 0.65 sn bullet-time verir)
    - Ch 5: *Gündöndü Mührü* (final 3-fazlı Boss kapısını açar).

### 5.2 5 Ülkeyi 3× Uzun, Çok Katlı, Anlamlı Aksiyon-Platformer Bölümlerine Dönüştür
- Her ülkeyi ~150–180 m uzunluğa ve **3 katlı dikey tasarıma** (zemin caddesi + çatı/balkon üst yolu + gizli hazine/kıvılcım geçitleri) genişlet.
- Her bölüm 3 net perdeli akışa sahip olsun: **Perde 1 (Keşif, dikey platform, mob savaşları, Lokum bulmacası) → Perde 2 (Zaman Dikişi Anı Zindanı + Mini-Boss + yeni yetenek & Zemberek) → Perde 3 (Yeni yetenekle son parkur + Ülke Boss Arenası + Fener/Kule Zirvesi)**.
- **Fenerler Checkpoint & Savaş Ödülü olsun:** Düşman kesmek/Parry asayı yakar; feneri yakmak **+2 Can yeniler, yakındaki mob'ları savurur, Atölye/Tılsım erişimi verir ve Checkpoint kaydeder**!

---

## FAZ 6 — DERLEME, GÖRSEL DOĞRULAMA & SHIPPING PAKETLEME

1. `lint_core.py`, `use_hero_buildings.py --check`, `use_npcs.py --check`, `use_enemies.py --check` hepsi `0 hata` vermeli.
2. `SunturnEditor Win64 Development` sıfır hata ile derlenmeli.
3. Sessiz Lumen kareleri (`1600×900`, `ue_silent.ps1`) çekip **tek tek kendi gözünle doğrula**:
   - `verify_wide_camera_jump.png`: Zıplama zirvesinde zemin + platform + Lale + düşmanlar net görünüyor mu?
   - `verify_hand_grip_macro.png`: `-SunturnMacroHand` ile Lale'nin eli asayı sıfır kaymayla kavrıyor mu?
   - `verify_combat_slash_poise.png`: 3D kesme yayı + eklemli düşmanlar + Odak barı + ucuz neon topsuz temiz aksiyon!
   - `verify_boss_duel_rework.png`: Fiziksel demir arena kapıları + eklemli Boss saldırı pozu + Can + Denge (Poise) Barı!
   - `verify_forge_upgrade_ui.png`: TR/EN Atölye / Ekipman & Tılsım Geliştirme menüsü (sıfır çakışma!).
   - `verify_memory_dungeon.png`: Zaman Dikişi içindeki gerçek oynanabilir Anı Zindanı (platformlar + Mini-Boss!).
   - `verify_lokum_action.png`: Lokum Kabuk Hücumu / Trambolin / Ağırlık Plakası.
4. `Paketle.bat oyna < nul` ile Win64 Shipping sürümünü `C:\Sunturn\Oyun\Sunturn.exe` olarak kur (`cook-check` 0 eksik).
5. Paketlenmiş `C:\Sunturn\Oyun\Sunturn.exe` ile sessiz duman testi yap, test save'lerini sil ki `C:\Sunturn\GUNDONDU.bat` sıfırdan tertemiz açılsın, ve tüm değişiklik + doğrulama görsellerini raporla.

## EK KRİTİK KURAL — ORI / HOLLOW KNIGHT ÖLÇEK & GENİŞ DÜNYA ORANI (FAZ 1'E DAHİL ET!)

Şu an Lale haritaya ve ekrana göre **çok büyük** (ekran yüksekliğinin ~%30'unu kaplıyor); bu yüzden binalar, platformlar, zıplama yayları ve Boss arenaları daracık hissettiriyor.

- **Hedef Ekran Oranı (*Hollow Knight / Ori* standardı):** Lale ekran yüksekliğinin yaklaşık **%14–17**'sini kaplamalı!
- **Yapılacaklar:**
  1. **Karakter & Yaratık Ölçeğini Sıkılaştır:** Lale'nin görsel/fizik ölçeğini (`SunturnBody.cpp` + `pk_staff_r3` + `feel.json` kapsül/hız/zıplama oranlarıyla uyumlu şekilde) yaklaşık **`0.78×`** civarına çek; Lokum ve standart mob'ları (`moth`, `crab`, `crow`) da buna orantılı küçült (`~0.80×`), ama **binaları, köprüleri ve `05:17 Gölge Bekçisi` Boss'unu büyük ve heybetli bırak** (Boss böylece Lale'nin yanında gerçekten devasa 2.5–3 katı bir dev gibi dursun!).
  2. **Kalıcı Geniş Dünya Kamerası (`18.5–20.5 m`):** Varsayılan kamera mesafesini `18.5–20.0 m` (Boss arenalarında ve yüksek sıçramalarda `21–22 m`) olarak sabitle (`st_feel_lab.cpp` + `probe_*.json` `camera` bloğu). Arka plan kartlarının (`backdrop`) kenar boşluğu görünmemesi için gerekirse backdrop kartlarının genişlik/yükseklik ve Y hizasını geniş kameraya göre hafifçe büyüt.
  3. **Daha Zengin ve Dolu Harita Yoğunluğu:** Açılan bu geniş görüş alanını boş bırakma — aynı ekrana **2–3 katlı platformlar, çatılar, asılı pogo fener zincirleri, kırılabilir gölge sandıkları/varilleri, gizli yan kovuklar, dönen çark tuzakları, Lokum ağırlık plakaları ve çoklu düşman grupları** sığdır.
  4. **Görsel Doğrulama Şartı:** `verify_wide_camera_jump.png` ve `verify_boss_duel_rework.png` karelerinde Lale'nin ekran yüksekliğinin ~%15'i civarında olduğunu, etrafında bol manevra alanı + çok katlı harita öğeleri göründüğünü ve arka plan kartlarının kenarının asla kesilmediğini gözünle doğrula.
