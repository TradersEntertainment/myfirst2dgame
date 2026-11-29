# Sunturn (Gündöndü) — Kurulum ve ilk deneme rehberi

Bu rehber seni adım adım götürür: Unreal Engine'i kurmak, projeyi bilgisayarına almak,
derlemek, açmak, denemek ve bana sonuçları göndermek. Acele etme; her adımın sonunda
"bunu gördüysen tamam" diye bir işaret var.

> **Önce dürüst bir not.** Bu proje şimdiye kadar **hiç gerçek bir Unreal Engine ile
> derlenmedi**. Ben (Claude) bulutta çalışıyorum; orada Unreal çalışmıyor. Kodu taklit bir
> derleyiciyle ve okuyarak kontrol ettim, ama gerçek derleyici başka şeyler de bulabilir.
> **İlk derlemenin hata vermesi çok olası ve tamamen normal.** Bu senin hatan olmaz ve hiçbir
> şeyi bozmaz. Hata çıkarsa yapacağın tek şey bir dosyayı bana göndermek (8. bölüm); ben
> düzeltirim, sen güncelleyip tekrar denersin. "Çalıştı" haberi ne kadar değerliyse
> "şu hatayı verdi" haberi de o kadar değerli.

---

## 0. Bu rehber ne işe yarar, ne kadar sürer?

**Ne işe yarar:** Sonunda bilgisayarında Unreal Editor açılacak ve **Play** düğmesine basınca
"probe" (deneme sahnesi) çalışacak.

**Probe nedir?** Henüz oyun değil. Bilgisayarında şu üç şeyin çalıştığını kanıtlayan küçük bir
test sahnesi:
1. **Motor** (Unreal Engine) projemizin kodunu derleyip çalıştırabiliyor mu?
2. **İçe aktarma** (import, yani bizim 3B modelleri ve sesleri Unreal'a taşıma) kendiliğinden
   çalışıyor mu?
3. **Görüntü**: ışık, gökyüzü, yazılar, renkler ve boyutlar doğru mu?

Sahnede bir ölçü tahtası, renkli oklar, ölçülü küpler, basit şekillerden yapılmış bir köy ve
Lale ile Lokum'un yer tutucuları (basit şekillerden geçici hâlleri) var. Gerçek oyun bu
temelin üstüne kurulacak.

**Ne kadar sürer:**

| | Senin uğraşın | Bekleme (bilgisayar çalışır, sen başka iş yapabilirsin) |
|---|---|---|
| Unreal'ı kurmak | 15 dakika | 1–4 saat (internet hızına bağlı, onlarca GB indirir) |
| Visual Studio'yu hazırlamak | 15 dakika | 20–60 dakika |
| Projeyi indirmek | 10 dakika | 5–15 dakika |
| Derlemek | 2 dakika | 5–30 dakika |
| İlk açılış | 5 dakika | 15–60 dakika (ilk seferde çok şey hazırlanır) |
| Deneme ve dosyaları göndermek | 20 dakika | — |

Toplam: yaklaşık **1–1,5 saat senin zamanın**, artı birkaç saat bekleme. İki akşama bölmek
çok iyi bir fikir: ilk akşam kurulumları başlat, ikinci akşam derle ve dene.

**Zaman kazandıran ipucu:** 2. bölümde Unreal inmeye başlayınca beklemene gerek yok; o inerken
3. bölüme (Visual Studio) ve 4. bölüme (projeyi indirmek) geçebilirsin. Ama **5. bölüme
(derleme) ancak 2. ve 3. bölümün ikisi de bittikten sonra** geç.

---

## 1. Gerekenler

- **Windows 11** (sende var).
- **Boş disk alanı: en az 150 GB**, mümkünse hızlı bir SSD'de. Kabaca: Unreal 50–70 GB,
  Visual Studio parçaları 10–20 GB, proje ve önbellekler 10–20 GB, geri kalanı güvenlik payı.
  (Epic kesin bir sayı vermiyor; bunlar kullanıcıların bildirdiği değerler.)
  Bakmak için: **Dosya Gezgini → Bu bilgisayar** — disklerin altında boş alan yazar.
- **Ekran kartı (GPU):** DirectX 12 destekli, tercihen **8 GB** veya daha fazla video belleği.
  Epic'in önerisi: NVIDIA RTX 2000 serisi, AMD RX 6000 serisi, Intel Arc A serisi veya daha
  yenisi. Daha eskisi de büyük ihtimalle çalışır ama ışık daha sade görünür ve yavaş olabilir.
  Bakmak için: **Ctrl+Shift+Esc** ile Görev Yöneticisi'ni aç → **Performans** → **GPU**.
  Sağ üstte kartın adı yazar. Ekran kartı sürücün güncel olsun (NVIDIA / AMD / Intel'in kendi
  uygulamasından güncelleyebilirsin).
- **RAM (bellek):** Epic 32 GB öneriyor. 16 GB ile de çalışır, sadece daha yavaş olur.
  Bakmak için: **Ayarlar → Sistem → Hakkında**.
- **Epic Games hesabı** (ücretsiz): <https://www.epicgames.com> üzerinden açabilirsin.
- **Yönetici izni:** Kurulumlar sırasında Windows birkaç kez "**Bu uygulamanın cihazınızda
  değişiklik yapmasına izin vermek istiyor musunuz?**" diye soracak. Bunlar beklenen
  sorular: **Evet** de. (Bilgisayarda yönetici olmayan bir hesapla oturum açtıysan bu
  sorularda yönetici şifresi istenir.)
- **İnternet:** Toplam 40–60 GB'tan fazla indirme olacak. Kotalı bir bağlantıdaysan dikkat.
- **GitHub hesabı** ve proje deposuna erişim: depo `TradersEntertainment/myfirst2dgame`.
  Tarayıcında <https://github.com/TradersEntertainment/myfirst2dgame> adresini açınca
  dosyaları görebiliyorsan erişimin var.

**Küçük bir kontrol:** **Dosya Gezgini**'nde `C:\Users` klasörünü aç. Senin kullanıcı
klasörünün adında Türkçe harf (ç ğ ı ö ş ü İ) var mı? Varsa paniğe gerek yok, devam et; ama
derleme hata verirse bunu bana söyle. Unreal'ın bazı araçları bu klasöre dosya yazıyor ve
Türkçe harfler bazen sorun çıkarıyor.

> **Ekranın Türkçe olabilir.** Bu rehberde düğme ve menü adlarını ekranda göründükleri gibi
> **İngilizce ve kalın** yazdım; ilk geçtiği yerde parantez içinde Türkçe anlamını verdim.
> Senin ekranın Türkçe ise, o anlamı arayarak doğru düğmeyi bulabilirsin.

---

## 2. Unreal Engine 5.8'i kurmak (Epic Games Launcher ile)

1. <https://www.unrealengine.com/download> adresine git, **Epic Games Launcher**'ı (Epic'in
   oyun ve motor yükleyicisi) indir ve kur. Açılınca Epic hesabınla giriş yap.
2. Sol taraftaki menüden **Unreal Engine**'e tıkla, sonra **en üstteki** sekmelerden
   **Library**'ye geç. Launcher Türkçe ise bu sekmenin adı **Kütüphane**'dir. Dikkat: sol
   menüde de bir "Kütüphane" var, o oyunların listesi; bize lazım olan üstteki sekme.
3. **ENGINE VERSIONS** (Türkçe: **MOTOR SÜRÜMLERİ**) yazısının yanındaki **+** düğmesine tıkla.
   Yeni bir motor kutusu belirir. (Burada zaten bir **5.8** kutusu varsa motor kuruludur:
   kutuda **Update / Güncelle** yazıyorsa basıp son düzeltme sürümüne getir ve 3. bölüme geç.)
4. Kutudaki sürüm numarasının yanındaki küçük oka tıklayıp **5.8** ile başlayan en yeni sürümü
   seç (bugün 5.8.4). **"5.9 Preview" seçme** — o bir deneme sürümü, bizim proje 5.8 için.
5. Kutudaki **Install** (kur) düğmesine bas. Küçük bir pencere açılır; 6. ve 7. adımlar bu
   pencerede.
6. **Kurulum yeri** (install location): varsayılanı bırak, genelde
   `C:\Program Files\Epic Games\UE_5.8` yazar. C diskin yetmiyorsa **Browse** (gözat) ile
   başka bir disk seçebilirsin, örneğin `D:\Epic Games\UE_5.8`. Seçtiğin yeri bir kâğıda yaz;
   `Derle.bat` motoru normalde kendisi bulur, ama bulamazsa bu yolu soracağız.
7. Aynı penceredeki **Options** (seçenekler) düğmesine bas. "Unreal Engine Installation
   Options" adında ya da ona benzer bir pencere açılır. Disk kazanmak için:
   - **Core Components** (çekirdek parçalar): **işaretli kalsın** (zaten değiştirilemez).
   - **Editor symbols for debugging** (hata ayıklama sembolleri): **işareti kaldır**.
     Kullanıcıların söylediğine göre bu tek başına kurulumu neredeyse iki katına çıkarıyor;
     bize gerekmiyor.
   - **Engine Source** (motorun kaynak kodu): işareti kaldır.
   - **Target Platforms** (hedef platformlar: Android, iOS, Linux …): hepsinin işaretini
     kaldır. Windows her zaman dahildir.
   - **Starter Content** ve **Templates and Feature Packs** (örnek içerikler): istersen
     kaldır, bize gerekmiyor.
   Bu adlar senin ekranında biraz farklı olabilir; mantık aynı: "symbols", "source" ve
   başka platformlar kapalı, gerisi olduğu gibi.
8. **Apply** (uygula) ile seçenek penceresini kapat, sonra **Install** ile kurulumu başlat.
   Windows izin isterse **Evet** de. İndirme başlar; kutuda bir ilerleme çubuğu görürsün.
   Onlarca GB indirir; bilgisayarı açık bırak ve uyku moduna geçmesin.

**Tamam işareti:** **Library** sekmesinde 5.8 kutusunda **Launch** (Türkçe: **Başlat**) düğmesi
görünüyorsa kurulum bitmiştir. Kutuda duraklat simgesi, yüzde ya da "Başlatılıyor" yazıyorsa
hâlâ iniyor demektir. **Launch'a basmana gerek yok**; projeyi daha sonra kendi
dosyasından açacağız.

**Takılırsan:** Bazı kişilerde (Kasım 2026) **Library** boş görünüyor ve **+** düğmesi hiçbir şey
yapmıyor. Epic bunu henüz düzeltmedi. Denenmiş bir çözüm yok, ama bildirilen bir yol:
Launcher'ın mağazasından herhangi bir ücretsiz oyunu kurmaya başla (sonra silebilirsin);
Launcher böylece eksik klasörlerini oluşturuyor. Bu yol kullanıcılardan duyuldu, Epic'ten
değil; olmazsa ekran görüntüsüyle bana yaz.

---

## 3. Visual Studio 2022'yi hazırlamak

Unreal, C++ kodunu derlemek için Visual Studio'nun derleyicisini kullanır. Sende Visual Studio
2022 var ama sürümünü ve hangi parçaların kurulu olduğunu bilmiyoruz. Şimdi kontrol edip
tamamlayacağız. (Visual Studio'yu açıp kullanman gerekmeyecek; sadece parçaları kurulu olsun.)

### 3.1 Sürümü kontrol et ve güncelle
1. **Başlat** menüsüne `installer` yaz ve **Visual Studio Installer**'ı (Visual Studio
   yükleyicisi) aç. Önce "yükleyicinin güncellenmesi gerekiyor" gibi bir soru çıkarsa
   **Update** / **Tamam** de; birkaç dakika sürer, sonra kendisi açılır.
2. **Visual Studio 2022** kartını bul. Kartta sürüm numarası yazar (ör. `17.14.…`).
   Unreal 5.8 için **17.14 veya daha yenisi** gerekiyor.
3. Kartta **Update** (güncelle) düğmesi varsa bas ve bitmesini bekle.
4. Kart yoksa ya da Visual Studio 2022 hiç görünmüyorsa: <https://visualstudio.microsoft.com>
   adresinden **Visual Studio 2022 Community** (ücretsiz) sürümünü indirip kur; aşağıdaki
   seçimleri kurulum sırasında yap.

> Installer Türkçe ise düğmeler şöyle görünür: **Update** = **Güncelleştir**, **Modify** =
> **Değiştir**, **Launch** = **Başlat**, **Workloads** = **İş yükleri**, **Individual
> components** = **Bağımsız bileşenler**, **Installation details** = **Yükleme ayrıntıları**.
> İş yüklerinin Türkçe adları: **C++ ile masaüstü geliştirme**, **C++ ile oyun geliştirme**,
> **.NET masaüstü geliştirme**.
>
> Bilgisayarında hem 2022 hem 2026 varsa sorun değil; bu bölümdeki her şeyi **2022** kartında yap.
>
> Bilgisayarında sadece **Visual Studio 2026** varsa: Unreal 5.8 bazı bilgisayarlarda onunla
> derlemeyi reddediyor ("Visual Studio 2022 must be installed" hatası bildirildi). En güvenli
> yol, yanına Visual Studio 2022 Community'yi de kurmak. İkisi birlikte sorunsuz yaşar.

### 3.2 Gerekli parçaları işaretle
1. Visual Studio Installer'da Visual Studio 2022 kartındaki **Modify** (değiştir) düğmesine bas.
2. **Workloads** (iş yükleri, yani hazır paketler) sekmesinde şunları işaretle:
   - **Desktop development with C++** (C++ ile masaüstü geliştirme) — **şart**.
   - **Game development with C++** (C++ ile oyun geliştirme) — **şart**.
   - **.NET desktop development** (.NET ile masaüstü geliştirme) — Epic listeliyor; işaretle.
   - Epic'in sayfası **.NET Multi-platform App UI development**'ı da listeliyor; bizim derleme
     yolumuz için gerekmiyor ve çok yer kaplıyor. **İşaretlemeyebilirsin.**
3. **Game development with C++** seçiliyken sağdaki **Installation details** (kurulum
   ayrıntıları) listesinde şunlar işaretli olsun:
   - **Windows 11 SDK** ya da **Windows 10 SDK** satırlarından biri (10.0.22621.0 tercih).
   - **Visual Studio Tools for Unreal Engine** (Unreal için Visual Studio araçları; eski
     sürümlerde adı "IDE support for Unreal Engine") — faydalı, işaretle.
   - **Unreal Engine installer** (Unreal yükleyicisi): **işareti kaldırabilirsin**, Launcher'ı
     zaten 2. bölümde kurdun.
4. Üstteki **Individual components** (tek tek bileşenler) sekmesine geç ve arama kutusuna
   yazarak şunların işaretli olduğundan emin ol:
   - `MSVC v143 - VS 2022 C++ x64/x86 build tools (Latest)` — C++ derleyicisinin kendisi.
   - `Windows 11 SDK (10.0.22621.0)` — Windows'un geliştirici dosyaları. Unreal 5.8 tam bu
     sürümü varsayılan olarak kullanıyor.
   Adlar birebir aynı olmayabilir; "MSVC v143" ve "10.0.22621" kısımlarını aramak yeterli.
5. Sağ alttaki **Modify** düğmesine bas ve bitmesini bekle (20–60 dakika).

**Tamam işareti:** Installer'da Visual Studio 2022 kartında **Update** düğmesi kalmamış,
sürüm `17.14` ile başlıyor ve **Launch** (başlat) görünüyor. Installer yeniden başlatma
isterse yeniden başlat; istemese de bir kez yeniden başlatmak iyi olur.

---

## 4. Projeyi bilgisayara almak

### 4.1 Nereye koyacağız?
Projeyi **`C:\Sunturn`** klasörüne koyacağız. Neden bu kadar kısa ve sade?
- Unreal'ın araçları **çok uzun dosya yollarında** bozuluyor (Windows'un 260 karakter sınırı).
- Yolda **Türkçe harf** (ç ğ ı ö ş ü) veya **boşluk** olunca derleme hataları bildirilmiş.
- **Masaüstü**, **Belgeler** ve **OneDrive** klasörleri Windows 11'de çoğu zaman OneDrive ile
  eşitleniyor. OneDrive, Unreal'ın yazdığı dosyaları kilitleyip "erişim engellendi" hatalarına
  yol açıyor.

Yani: **Masaüstü değil, Belgeler değil, OneDrive değil. `C:\Sunturn`.**

### 4.2 Yol A (önerilen): GitHub Desktop
1. <https://desktop.github.com> adresinden **GitHub Desktop**'ı indir, kur ve GitHub
   hesabınla giriş yap (**Sign in to GitHub.com**; tarayıcı açılır, orada onayla). Ardından
   ad ve e-posta soran bir "Configure Git" ekranı gelebilir; olduğu gibi **Finish** /
   **Continue** de.
2. Menüden **File → Clone repository…** (dosya → depoyu kopyala) seç.
3. **GitHub.com** sekmesinde listeden `TradersEntertainment/myfirst2dgame`'i seç.
   (Listede yoksa **URL** sekmesine geç ve
   `https://github.com/TradersEntertainment/myfirst2dgame` yaz.)
4. Alttaki **Local Path** (bilgisayardaki yer) kutusundaki yazıyı **tamamen sil** ve
   `C:\Sunturn` yaz. (`C:\Sunturn` klasörü daha önce yoksa en iyisi; varsa **boş** olmalı,
   yoksa GitHub Desktop kopyalamayı reddeder.)
5. **Clone** (kopyala) düğmesine bas. Birkaç yüz MB indirir.
6. Çok önemli: **doğru dalı** (branch, yani projenin bir sürüm hattı) seç. Üstteki
   **Current Branch** (şu anki dal) düğmesine tıkla ve listeden
   **`claude/quirky-pascal-11u958`** dalını seç. (Listede yoksa önce **Fetch origin**'e bas.)

**Tamam işareti:** `C:\Sunturn\Sunturn` klasöründe **`Sunturn.uproject`** ve **`Derle.bat`**
dosyalarını görüyorsun.

> İsimler iki kez "Sunturn" diye geçiyor, bu doğru: `C:\Sunturn` deponun tamamı,
> `C:\Sunturn\Sunturn` ise Unreal projesinin kendisi. Bu rehberde **proje klasörü** dediğim
> yer hep **`C:\Sunturn\Sunturn`**.
>
> **Choose…** düğmesiyle klasör seçtiysen GitHub Desktop sonuna depo adını ekler ve proje
> `C:\Sunturn\myfirst2dgame\Sunturn` olur. Bu da sorunsuz çalışır, yeniden indirmene gerek
> yok; sadece bu rehberde `C:\Sunturn\Sunturn` gördüğün her yerde kendi yolunu düşün.

> Windows dosya uzantılarını gizleyebilir: `Sunturn.uproject` sadece **Sunturn** diye ve
> Unreal simgesiyle, `Derle.bat` da **Derle** diye ve dişli simgesiyle görünebilir. Bu normal.

### 4.3 Yol B (alternatif): git komut satırı
Git for Windows kuruluysa, **Başlat** menüsünde `cmd` yazıp **Komut İstemi**'ni aç ve şunu
yapıştır:
```
git clone -b claude/quirky-pascal-11u958 https://github.com/TradersEntertainment/myfirst2dgame.git C:\Sunturn
```
Depo gizliyse bir tarayıcı penceresi açılıp GitHub girişi ister. Daha sonra güncellemek için:
```
cd /d C:\Sunturn
git pull
```

---

## 5. Derlemek (build)

"Derlemek", projenin C++ kodunu bilgisayarının çalıştırabileceği bir dosyaya çevirmek demek.
Unreal Editor açılmadan önce bunun yapılması gerekiyor.

### 5.1 Yol A (önerilen): `Derle.bat`'a çift tıkla
Bu küçük dosyayı senin için yazdım. Unreal'ı kendisi bulur, derler, **tüm çıktıyı bir
dosyaya kaydeder** ve sonunda büyük harflerle sonucu söyler. Hata olursa göndermen gereken
dosya hazır olur.

1. Unreal Editor açıksa kapat.
2. `C:\Sunturn\Sunturn` klasöründe **`Derle.bat`**'a çift tıkla.
3. Windows "Windows bilgisayarınızı korudu" gibi mavi bir uyarı gösterirse: **Daha fazla
   bilgi** (More info) → **Yine de çalıştır** (Run anyway). Bu dosya sadece Unreal'ın kendi
   derleme aracını çağırıyor; hiçbir şey silmiyor.
4. Siyah bir pencere açılır. 5–30 dakika sürebilir; pencere uzun süre hiçbir şey yazmadan
   durabilir. **Bu normal, kapatma.** (Merak edersen derleme sürerken
   `C:\Sunturn\Sunturn\Saved\Logs\SunturnBuild.log` dosyasını Not Defteri ile açıp
   bakabilirsin.)
5. Sonunda pencerede tüm çıktı görünür ve en altta büyük bir satır çıkar:
   - **`BASARILI`** → harika! 6. bölüme geç.
   - **`HATA`** → hiç sorun değil, beklenen bir şey. Pencerede hatalı satırlar da listelenir.
     Bana **`C:\Sunturn\Sunturn\Saved\Logs\SunturnBuild.log`** dosyasını gönder (8. bölüm).
     İstersen pencerenin ekran görüntüsünü de ekle.
   - "**Unreal Engine 5.8 bulunamadi**" → önce Launcher'da kurulumun gerçekten bittiğine bak
     (5.8 kutusunda **Launch** yazmalı). Bittiyse motoru alışılmadık bir yere kurmuşsun:
     - Motorun yerini bul: 2. bölümde kâğıda yazdığın yol. Yazmadıysan **Dosya Gezgini**'nde
       motoru kurduğun diski aç ve sağ üstteki arama kutusuna `UE_5.8` yaz. İçinde
       **Engine** klasörü olan klasör lazım (ör. `E:\Oyunlar\Epic Games\UE_5.8`). O
       klasördeyken Dosya Gezgini'nin üstündeki adres çubuğuna tıklarsan tam yolu görür ve
       **Ctrl+C** ile kopyalayabilirsin.
     - `Derle.bat`'a sağ tıkla → **Not Defteri'nde düzenle** (Edit in Notepad). Görmüyorsan
       **Diğer seçenekleri göster** → **Düzenle** (Edit).
     - En üstteki `set "UE_DIR="` satırını bul. Eşittir işaretiyle tırnağın **arasına** yolu
       yaz; satır şöyle olsun: `set "UE_DIR=E:\Oyunlar\Epic Games\UE_5.8"`
     - **Ctrl+S** ile kaydet, Not Defteri'ni kapat ve `Derle.bat`'a tekrar çift tıkla. Başka
       hiçbir satırı değiştirme.
6. Herhangi bir tuşa basınca pencere kapanır. (Pencere açılıp hemen kapanıyorsa bkz. 9.
   bölüm.)

### 5.2 Yol B (alternatif): Visual Studio ile
`Derle.bat` bir sebeple çalışmazsa:
1. `Sunturn.uproject`'e sağ tıkla → **Diğer seçenekleri göster** (Show more options) →
   **Generate Visual Studio project files** (Visual Studio proje dosyalarını oluştur). Bu
   satırı göremiyorsan Yol C'ye geç ve bana yaz.
2. Aynı klasörde `Sunturn.sln` dosyası belirir. Çift tıkla; Visual Studio açılır.
3. Üstteki araç çubuğunda iki açılır kutu var: birini **Development Editor**, diğerini
   **Win64** yap.
4. Menüden **Build → Build Solution** (derle → çözümü derle) ya da **Ctrl+Shift+B**.
5. Hatalar için **Error List** (hata listesi) penceresine **güvenme**; orada derlemeyle ilgisi
   olmayan yüzlerce "IntelliSense" uyarısı çıkar. Bunun yerine **View → Output** (görünüm →
   çıktı) penceresini aç, **Show output from:** kutusunu **Build** yap, içine tıkla,
   **Ctrl+A** ve **Ctrl+C** ile hepsini kopyala, Not Defteri'ne yapıştırıp kaydet ve bana
   gönder.

### 5.3 Yol C (en son çare): sadece çift tıklamak
Hiç derlemeden `Sunturn.uproject`'e çift tıklarsan Unreal "**The following modules are
missing or built with a different engine version: Sunturn. Would you like to rebuild them
now?**" (modüller eksik, şimdi derleyeyim mi?) diye sorar. **Yes** (evet) dersen kendisi derler.
Çalışabilir, ama başarısız olursa sadece "could not be compiled" der ve neden olduğunu
göstermez. Bu yüzden Yol A'yı tercih ediyoruz.

---

## 6. İlk açılış

`Derle.bat` **BASARILI** dediyse `C:\Sunturn\Sunturn\Sunturn.uproject`'e çift tıkla.

**Kendiliğinden olacaklar:**
1. **Unreal Editor açılır.** Önce küçük bir açılış penceresi (yüzde sayacıyla) görünür; editör
   ilk seferde birkaç dakika sonra açılır. Bir motor sürümü seçmeni isterse **5.8**'i seç.
   Windows Güvenlik Duvarı "Unreal Editor'ün ağ erişimine izin ver" gibi bir soru sorarsa
   **İzin ver** de (İptal de olur; bu deneme için ağ gerekmiyor). Windows "bu dosyayı nasıl
   açmak istiyorsun?" diye sorarsa 9. bölümdeki ilgili satıra bak.
2. **Shader derlemesi** (shader: ekran kartının resim çizmek için kullandığı küçük programlar).
   İlk açılışta binlerce tanesi hazırlanır. Açılış ekranında yüzde ilerler; editör açıldıktan
   sonra da sağ altta "Compiling Shaders" ya da benzer bir sayaç bir süre görünebilir.
   **10–40 dakika** sürebilir. Bu sadece ilk sefer böyle uzun.
3. **Otomatik içe aktarma (kurulum betiği):** Editör yüklenince projeye eklediğim Python betiği
   kendiliğinden çalışır ve bizim 3 modelimizi (ölçü tahtası, oklar, küp) ve 239 ses dosyasını
   Unreal'a aktarır. Hiçbir pencere açmaz; editör donmaz. Birkaç dakika ile yarım saat arası
   sürebilir.

**Bittiğini nasıl anlarsın:**
- Menüden **Window → Output Log** (pencere → çıktı günlüğü) aç. (Editörün en alt
  şeridinde de **Output Log** yazan bir düğme olabilir; o da aynı pencereyi açar.) Kurulumun satırları
  **`[sunturn]`** ile başlar; çalışırken en az 5 saniyede bir `import progress: …` yazar.
- Bitince şuna benzer bir satır görürsün:
  **`Sunturn setup finished: 3 meshes, 239 sounds, 0 errors`**
  (Sayılar biraz farklı olabilir; "errors" 0 değilse de sorun değil, bana dosyayı gönder.)
- Aynı satırlar şu dosyada da var: **`C:\Sunturn\Sunturn\Saved\Logs\SunturnSetup.log`**
  (Not Defteri ile açabilirsin). Son satırı "Sunturn setup finished" ise iş bitmiştir.

**Bu sırada yapmaman gerekenler:**
- Editörü **kapatma** (kapatırsan da bir şey bozulmaz; bir sonraki açılışta kaldığı yerden
  devam eder, ama zaman kaybedersin).
- **Content Browser**'da (içerik tarayıcısı) dosyaları taşıma, silme, yeniden adlandırma.
- Bilgisayarı uyku moduna sokma.
- **Play**'e basma. İçe aktarma Play sırasında da devam ediyor ama bunun düzgün çalıştığını
  henüz bilmiyoruz; basarsan pembe kutular görürsün (bkz. 9). **İlk Play'i
  "Sunturn setup finished" satırını gördükten sonra yap.**

Bu arada editörün ortasındaki görüntü **boş veya karanlık** olabilir. Bu normal: sahnedeki her
şey **Play**'e basınca kod tarafından yaratılıyor.

Editörü kapatırken kaydetmek isteyip istemediğini soran bir pencere çıkarsa **Don't Save**
(kaydetme) de. Kurulum betiği kendi dosyalarını zaten kaydediyor; eksik kalan olursa bir
sonraki açılışta tamamlıyor.

---

## 7. Oynat (Play)

1. Editörün üstündeki araç çubuğunda yeşil **▶ Play** (oynat) düğmesine bas.
   Editör penceresini tam ekran yaparsan görüntü daha büyük olur.
2. **Önce resmin içine bir kez tıkla.** Tıklamazsan tuşlar oyuna değil editöre gider.
3. Oyun sırasında fare imleci görünmez; bu normal. İmleci geri almak için **Shift+F1**'e bas
   (bu sırada bilgi paneli de açılıp kapanabilir, önemli değil). Bitirmek için araç çubuğundaki
   kırmızı kare **Stop** (durdur) düğmesine bas. **Esc** de genelde oyunu durdurur.

### Tuşlar
| Tuş | Ne yapar |
|---|---|
| **A / D** (veya sol / sağ ok) | Lale yürür, kamera onu takip eder |
| **Shift** (basılı) | Acele eder (daha hızlı yürür) |
| **Tab** (basılı) + **A / D** | Saati geri / ileri çevirir (saniyede 2 saat). Tab basılıyken Lale yürümez |
| **Fare tekerleği** | Saati çevirir: her tık 15 dakika (yukarı = ileri) |
| **F1** | Bilgi panelini aç/kapat (sol üstte: fps, saat, varlık sayıları, son günlük satırları) |
| **F2** | Görüntü kalitesini sırayla değiştirir (sağ üstte yazar) |
| **F5** | Verileri ve içe aktarılanları yeniden yükler |
| **F9** | Rapor dosyası yazar **ve** ekran görüntüsü alır |
| **F3** | Görüntü tel kafes / düz olduysa normale döndürür |

Oyun kolu (gamepad) da çalışır: sol çubuk yürür, **LB / RB** saati çevirir.

### Ne görmelisin?
Başladığında saat **12:30** (öğle). İlk yürüyüşe kadar kamera sabit "kalibrasyon" açısında
durur; bu açı **`C:\Sunturn\previews\assets\cal\cal_scene_expected.jpg`** resmiyle aynı açıdır.
O resmi açıp yan yana koy ve **sadece üç şeyi karşılaştır: ortadaki tahta, soldaki renkli
oklar ve sağdaki küpler.** Bunların **konumları ve boyutları** benzer olmalı. **Işık, gökyüzü
ve renk tonları farklı olacak** (o resim başka bir programda, sade bir ışıkla çizildi). Lale,
Lokum, fener, köy, ağaçlar, sis ve bulutlar o resimde **yok**; Unreal'da görmen normal.

Sahnede, ortadan dışa doğru:
- **Ortada ölçü tahtası:** üstünde "**ÖN · FRONT**" yazan beyaz bir pano, altında Türkçe
  harfler, renk kareleri, griden siyaha basamaklar ve parlayan beyaz bir kare ("EMIT 10").
  Sağ üst köşesinde küçük yeşil bir yaprak. İki ayak üstünde duruyor.
- **Solda renkli oklar:** kırmızı ok **sağa**, yeşil ok **yukarı**, mavi ok **içeri, uzağa**
  doğru (kısa görünür, bu doğru).
- **Sağda damalı küpler:** öndeki büyük, arkaya doğru küçülerek dizilmiş küpler; en uzaktaki
  çok küçük, tahtanın sağ üst köşesi yakınında.
- **Lale'nin yer tutucusu:** okların hemen solunda lacivert bir silindir, üstünde açık
  kahverengi bir top (baş) ve hasır renkli bir şapka diski. Yanında **Lokum**: küçük,
  basık, zeytin rengi bir top ve üstünde minik sarı bir küp (feneri).
- **Sağda bir fener direği:** ince koyu bir direk, tepesinde krem renkli bir kutu.
- Etrafta: kum renkli bir yol, yol boyunca küçük turuncu-kahve küpler, en önde bulanık koyu
  yeşil bitki şekilleri (ortası boş bırakıldı), arkada krem evler ve kiremit renkli konik
  çatılar, daha arkada ağaçlar (kahverengi gövde, yeşil top), en uzakta mor tonlu konik
  dağlar, yeşil bir zemin ve gökyüzü. Hepsi basit şekillerden; gerçek modeller daha sonra.

Ekranın üstünde ve köşelerinde:
- **Üst ortada:** koyu bir şeridin üstünde süslü harflerle **SUNTURN · GÜNDÖNDÜ**, altında
  `ğ ü ş ı ö ç İ Ğ Ü Ş Ö Ç â î û · — …` satırı, onun altında el yazısı gibi
  "*Dedem kasabanın saatini kurardı.*"
- **Sağ üstte:** `Kalite / Quality: …`
- **Sol altta:** pirinç renkli yarım daire bir saat kadranı, üstünde güneş noktası, saat
  `12:30` ve altında o saatin adı (İngilizce, ör. "noon").
- **Sağ altta:** altı renk çubuğu (kırmızı, yeşil, mavi, gri, turuncu, lacivert) ve altlarında
  renk kodları.
- **Alt ortada:** tuş yardım satırları.
- Kuş sesleri (gündüz ortam sesi). F tuşlarına basınca küçük bir "tık" sesi.

**Geceye çevirince** (Tab basılıyken D'ye 4–5 saniye bas ya da tekerleği çevir; saat
21:00–23:00 olsun): gökyüzü kararır, kadranda güneşin yerine ay çıkar, fener ve tahtadaki
parlak kare belirginleşir, kuş seslerinin yerini cırcır böcekleri alır.

---

## 8. Bana ne göndereceksin?

### Derleme başarılı olduysa ve editör açıldıysa
Sırayla:
1. **Play**'e bas, resmin içine tıkla. **Hiçbir tuşla yürümeden** (A/D'ye basmadan) **F9**'a
   bas. Bu, gündüz ekran görüntüsü ve rapor demek. Yarım saniye sonra ekranda "Rapor
   yazıldı: …" ve görüntünün kaydedildiği klasör 10 saniye yazar.
2. **Tab basılıyken D'ye** basarak (ya da tekerlekle) saati gece 22:00 civarına getir. Yine
   yürümeden **F9**'a bas. Bu, gece ekran görüntüsü.
3. İstersen sonra serbestçe dolaş, F1 ve F2'yi dene.
4. **Stop**'a bas ve şu dosyaları topla:

| # | Dosya | Ne |
|---|---|---|
| 1 | `C:\Sunturn\Sunturn\Saved\Screenshots\WindowsEditor\` içindeki **iki** `ScreenShot…png` | Gündüz ve gece görüntüleri. Klasörün adı biraz farklı olabilir; tam yeri F9'dan sonra ekranda ve raporda yazıyor. |
| 2 | `C:\Sunturn\Sunturn\Saved\SunturnDiagnostics.txt` | F9 raporu (her F9'da yenilenir; son hâli yeterli) |
| 3 | `C:\Sunturn\Sunturn\Saved\Logs\SunturnSetup.log` | İçe aktarma günlüğü |
| 4 | Birkaç cümle | Ne gördün, ne duydun, F1 panelindeki fps sayısı kaç, nerede zorlandın |

F9 ekran görüntüsü oluşmazsa: **Win+Shift+S** ile ekranın bir bölümünü seç (Ekran Alıntısı
Aracı), sonra **Ctrl+V** ile doğrudan sohbete yapıştır.

### Derleme hata verdiyse
1. `C:\Sunturn\Sunturn\Saved\Logs\SunturnBuild.log` (Visual Studio yolunu kullandıysan
   **Output** penceresinden kopyaladığın metin).
2. İstersen siyah pencerenin ekran görüntüsü.

### Editör çöktüyse ya da açılmadıysa
1. Hata penceresinin ekran görüntüsü.
2. `C:\Sunturn\Sunturn\Saved\Logs\Sunturn.log` (Unreal'ın kendi günlüğü).
3. Varsa `C:\Sunturn\Sunturn\Saved\Logs\SunturnSetup.log`.

### Dosyaları Claude sohbetine nasıl eklersin?
- En kolayı: dosyayı Dosya Gezgini'nden **sürükleyip sohbet penceresine bırak**.
- Ya da mesaj kutusunun yanındaki ataç ya da **+** biçimindeki düğmeye tıkla ve dosyayı seç.
- Bir metin dosyası eklenmiyorsa: Not Defteri ile aç, **Ctrl+A**, **Ctrl+C**, sohbete **Ctrl+V**.
- `Saved` klasörü sen projeyi ilk açtığında ya da derlediğinde oluşur; daha önce görmemen
  normal.

---

## 9. Takılırsan

| Belirti | Ne demek | Ne yap |
|---|---|---|
| `Derle.bat`'a çift tıklayınca siyah pencere açılıp **hemen kapanıyor** | Dosya bozulmuş ya da başka bir yoldan (zip, e-posta) gelmiş olabilir | Bana yaz; o arada 5.2'deki Visual Studio yolunu dene. |
| `Sunturn.uproject`'e çift tıklayınca Windows "**bu dosyayı nasıl açmak istiyorsun?**" diye soruyor ya da Not Defteri açılıyor | Windows `.uproject` dosyalarını Unreal'la eşleştirmeyi unutmuş | Pencereyi kapat. Editörü 9. bölümün sonundaki **güvenli mod** komutuyla aç, sadece sondaki ` -SunturnSafe` kısmını yazma. |
| Açarken motor sürümü sorusu çıkıyor (**Select Unreal Engine Version**) | Windows `.uproject` dosyasını hangi motorla açacağını bilmiyor | **5.8**'i seç. Proje "dönüştürmek" (convert) isterse **yapma**; pencereyi kapat ve bana ekran görüntüsünü gönder. |
| "**…modules are missing or built with a different engine version… rebuild them now?**" | Derleme yapılmamış ya da güncellemeden sonra yeniden yapılmamış | **No** de, editörü kapat, `Derle.bat`'ı çalıştır, sonra tekrar aç. |
| `Derle.bat` **HATA** diyor | Kodda gerçek derleyicinin bulduğu bir sorun var (beklenen) | `Saved\Logs\SunturnBuild.log`'u gönder. Başka bir şey değiştirme. |
| Hata içinde "**Live Coding**" geçiyor | Unreal Editor açıkken derlemeye çalıştın | Editörü kapat, `Derle.bat`'ı tekrar çalıştır. |
| Hata içinde "**Visual Studio 2022 must be installed**" ya da derleyici/SDK bulunamadı | Visual Studio parçaları eksik | 3. bölüme dön, parçaları işaretle, sonra tekrar dene. |
| Editör açılıyor ama **Play**'de görüntü **simsiyah** | Işık ya da kamera sorunu olabilir | **F1**'e bas; bilgi paneli görünüyorsa kod çalışıyor demektir. **F9**'a bas ve 8. bölümdeki dosyaları gönder. |
| Tahta, oklar ve küpler yerine **pembe kutular** ve mor bir uyarı paneli | İçe aktarma henüz bitmedi ya da çalışmadı | Output Log'da "Sunturn setup finished" satırını bekle, sonra **F5**'e bas ya da **Stop** ve tekrar **Play**. Olmazsa `SunturnSetup.log`'u gönder. |
| Ekranda "**Varlıklar henüz içe aktarılmadı…**" notu | Aynı durum: içe aktarma bitmedi | Yukarıdaki gibi: bekle, sonra **F5**. |
| Hiç **yazı yok** (başlık, saat, yardım satırları görünmüyor) | Yazı tipi yolu çalışmamış olabilir | **F9**'a bas (yazı görünmese de rapor yazılır) ve dosyaları gönder. |
| **Tuşlar hiçbir şey yapmıyor** | Görüntüye tıklanmamış | Önce resmin içine tıkla. Hâlâ olmuyorsa bana yaz; bir yedek ayar var (`Config\DefaultInput.ini` içindeki açıklamada), birlikte açarız. |
| Bir F tuşundan sonra görüntü **tel kafes, düz ya da yeşil/kırmızı** oldu | Unreal'ın kendi hata ayıklama tuşu araya girdi | **F3**'e bas (normal görüntüye döner) ve bunu bana söyle. |
| `Saved\Logs\SunturnSetup.log` **yok** | Python kurulum betiği hiç çalışmadı | Editörü açık tut, **Output Log**'da `[sunturn]` ara. **Edit → Plugins** (düzen → eklentiler) penceresinde "Python Editor Script Plugin"'in açık olduğuna bak. `Saved\Logs\Sunturn.log`'u gönder. |
| Günlükte "**.ogg**" ile ilgili hata, ortam sesi yok | Unreal bu sürümde `.ogg` ses dosyalarını almıyor olabilir | Zararsız: görüntü testi yine geçerli. `SunturnSetup.log`'u gönder, ben `.wav` sürümlerini eklerim. |
| Çok **düşük kare hızı** (fps; F1 panelinde yazar), takılma | Ekran kartı Lumen gibi ağır ışıklandırmayı zorlanıyor | **F2**'ye birkaç kez bas: "Medium, Lumen off" ya da "Low, Lumen off". Yetmezse editörü güvenli modda aç (aşağıda). |
| **Stop**'tan sonra editördeki görüntü düşük kalitede (bulanık, sade) kaldı | F2 ile değiştirdiğin kalite bazı durumlarda Stop'ta geri alınmıyor | **Play**'e bas, sağ üstte **Epic + Lumen** yazana kadar **F2**'ye bas, sonra **Stop**. |
| Editör çöküyor | — | Hata penceresinin görüntüsünü ve `Saved\Logs\Sunturn.log`'u gönder. |

**Güvenli mod (-SunturnSafe):** Ek görsel katmanları (bulutlar ve benzerleri) kapatır. Editörü
kapat, **Başlat**'a `cmd` yaz, **Komut İstemi**'ni aç ve şunu yapıştır. İlk tırnak içindeki yol
motorun kurulu olduğu klasördür; **senin bilgisayarında motor `D:\Epic Games\UE_5.8`
klasöründe**, o yüzden senin için doğru satır şu:
```
"D:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Sunturn\Sunturn\Sunturn.uproject" -SunturnSafe
```
(Motoru varsayılan yere kuran biri için aynı satır `"C:\Program Files\Epic Games\UE_5.8\Engine\…"`
diye başlar. Emin değilsen `Sunturn\Derle.bat` çalışırken ekrana yazdığı "Motor / Engine" satırına bak.)
Sağ üstteki kalite yazısının sonunda `(-SunturnSafe)` görünüyorsa güvenli moddasın.

---

## 10. Sonraki sefer güncellemek

Ben bir düzeltme gönderdiğimde:
1. Unreal Editor'ü **kapat**.
2. **GitHub Desktop**'ta **Current Branch**'in hâlâ `claude/quirky-pascal-11u958` olduğuna bak
   (ben başka bir dal söylersem onu seç). **Fetch origin**'e bas; **Pull origin** düğmesi
   çıkarsa ona da bas. (Komut satırı kullanıyorsan: `cd /d C:\Sunturn` ve `git pull`.)
3. `C:\Sunturn\Sunturn\Derle.bat`'a çift tıkla, **BASARILI**'yı bekle.
4. `Sunturn.uproject`'i aç. Kurulum betiği sadece yeni ya da değişmiş dosyaları içe aktarır;
   ikinci açılış çok daha hızlıdır.
5. **Play**, F9, dosyaları gönder — aynı döngü.

Proje klasöründeki dosyaları elle değiştirdiysen GitHub Desktop "çakışma" (conflict) diyebilir.
Öyle olursa hiçbir şeye basma, ekran görüntüsünü gönder.

---

## 11. İsteğe bağlı: bilgisayarını Claude'a bağlamak

Ben bulutta çalışıyorum ve senin bilgisayarına kendiliğimden ulaşamam; bu yüzden her deneme
"sen çalıştır, bana gönder" diye ilerliyor. Bunu kısaltmanın denenmiş bir yolu var: bilgisayarında
bir **yardımcı Claude oturumu** açmama izin verirsin; derlemeyi, hata düzeltmeyi ve günlükleri
okumayı o yapar, ben buradan yönetirim.

1. Bilgisayarında **Claude Code** kurulu olmalı ve **benimle konuştuğun hesapla** açık olmalı
   (kontrol: komut satırında `claude` yaz, içinde `/status` yaz; hesap farklıysa `/login`).
   Sonra `/exit` ile çık.
2. **Başlat** menüsüne `cmd` yazıp **Komut İstemi**'ni aç ve sırayla şunları yaz:
   ```
   cd /d C:\Sunturn
   claude remote-control
   ```
   Komut Claude'un sohbet kutusuna değil, **düz komut satırına** yazılır.
3. Sorulara cevap: "Trust C:\Sunturn?" → **y**, "Enable Remote Control?" → **y**,
   "Choose [1/2]" → **1** (same-dir). Ekranda **Connected** yazınca tamam.
4. **Bu pencereyi kapatma.** Bana "açtım" yaz. İlk seferde Claude uygulamasında bir **onay kartı**
   çıkar (bu oturumun bilgisayarını kullanmasına izin veriyor musun diye); kabul et.
5. Yardımcı oturum komut çalıştırmak için izin sorarsa onayla (oturum boyunca izin veren
   seçeneği seçersen her komutta sormaz). Unreal Editor ekranında kendiliğinden açılabilir;
   dokunma. Durdurmak için o pencerede **Ctrl+C**.

Yardımcı tuşa basamaz: **Play** ve **F9** yine sende (7. ve 8. bölüm). Bağlantı kurulamazsa da
sorun değil; bu rehberdeki elle yapılan yol her zaman çalışır.

---

## 12. Işık maketini denemek

**Saat Bahçesi** bir *ışık maketi*dir: mekaniğin deneme düzeneği; **oyunun görüntüsü değildir.**
Tebeşir beyazı bir mimar maketi gibi yapıldı; içindeki tek renk ışıktır. Dört aynı ev, bir yol,
Lale, Lokum ve fenerler var. Amacı, kuralı elinle denemek ve neyin yanlış hissettirdiğini bize
söylemen.

**Başlatmak:** önce her zamanki gibi `Derle.bat` ile derle (editör kapalı). Sonra
`C:\Sunturn\Sunturn\Oyna.bat` dosyasına çift tıkla. Editör penceresi açılmaz; maket tam ekran
açılır (ilk açılış 30–60 saniye sürebilir). Kapatmak için **Esc** (Alt+F4 de çalışır).

| Tuş | Ne yapar |
|---|---|
| **A / D** | Lale yürür (**Shift** ile acele) |
| **Tab** (basılı) + **A / D**, ya da **fare tekeri** | Göğü (saati) çevirir |
| **E** (dokun) | Lokum'un fenerini yak · mum al / yerine koy · mumu bir fenere ya da Lokum'a tut |
| **E** (basılı tut, ~0,6 sn) | Söndür (Lokum'un feneri, bir kapı feneri ya da elindeki mum) |
| **Q** | Lokum: kal / gel |
| **Esc** | Maketi kapatır (çıkış) |
| Oyun kolu | **X** = E, **Y** = Q, **LT** = Tab, **LB / RB** göğü çevirir |

Ekranın altında, o anda E ve Q'nun ne yapacağı yazar. Sol üstte dört deneme sırayla belirir;
dördü de olunca tek bir cümle çıkar. Puan yok, kaybetmek yok.

**Esc — çıkış:** Esc'ye bastığında maket hemen ve temiz biçimde kapanır (otomatik çekimlerin
kullandığı aynı çıkış). Lokum'un feneri zaten yanıyorsa E artık "E — Lokum'un fenerini yeniden yak"
der: yeni bir kibrit, göğün o anki saatini verir ve eskisinin yerini alır; feneri zaten göğün
saatindeyse E hiçbir şey önermez.

Ne denemeli: Lokum'un fenerini yak, ona "kal" de; göğü çevir ve onun ışığındaki evin kendi
saatinde kaldığını gör. Teneke kutudan bir mum al, ateşi Lokum'dan al, bir kapı fenerine taşı.
Sokakta aynı anda üç ayrı saat olsun.

**Bize ne söyle:** neyin şaşırttığını, neyin yavaş ya da sıkıcı geldiğini (Lokum bilerek yavaş),
ışığın gündüz görünüp görünmediğini, bir kuralın yanlış hissettirdiği anı. F9 her zamanki gibi
rapor ve ekran görüntüsü yazar (`Saved\SunturnDiagnostics.txt`, `Saved\Screenshots\...`).

Elle başlatmak istersen (Oyna.bat yerine):
`"<motor klasörü>\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Sunturn\Sunturn\Sunturn.uproject" -game -fullscreen -SunturnProbeFile=probe_demo`
— sona `-SunturnDemoState=t1` eklersen hazır bir sahneyle başlar, `-SunturnNoHud` yazıları gizler.

*(English: `Oyna.bat` starts the light maquette, a test rig for the mechanic, full screen with
`-game -fullscreen -SunturnProbeFile=probe_demo`; build with `Derle.bat` first; Esc quits (Alt+F4 too).
Keys: A/D walk, Tab+A/D or wheel turn the sky, E use, hold E put out, Q Lokum stay/come. At a lit
Lokum, E reads "rekindle" — a fresh flame at the sky's hour replaces his — and offers nothing when his
hour already is the sky's.)*

---

## 13. His laboratuvarını denemek (hareket denemesi)

**His laboratuvarı** bir *deneme düzeneğidir*: hareketin elde nasıl hissettirdiğini denemek için
yapılmış beyaz bir şerit. **Oyunun görüntüsü değildir.** İçindeki beyaz kukla Lale değildir; yalnız
ağırlığı görmek için vardır. Şeridin en sağ bölümü (üçüncü bölüm) hâlâ yalnız beyaz dekordur; ekranda
"bu aşamada yapılmadı" yazar.

**Başlatmak:** önce her zamanki gibi `Derle.bat` ile derle (editör kapalı). Sonra
`C:\Sunturn\Sunturn\Hisset.bat` dosyasına çift tıkla. Editör penceresi açılmaz; laboratuvar tam ekran
açılır (ilk açılış 30–60 saniye sürebilir). **Kapatmak için Esc.**

| Tuş | Ne yapar |
|---|---|
| **A / D** (oyun kolunda sol çubuk) | hareket; **Shift** ile yürür |
| **Boşluk** (kolda **A**) | zıplar |
| **Esc** | çıkış |

Düzeneğin tuşları (denemeyi yöneten yardımcı içindir; hiçbiri ekranda neyin seçili olduğunu yazmaz):

| Tuş | Ne yapar |
|---|---|
| **1 / 2** | birinci kör seçim (iki ayar) |
| **3 / 4 / 5** | ikinci kör seçim (üç ayar); ekranda yalnız "ayar seçildi" yazar |
| **R**'ye uzun bas (yaklaşık üçte bir saniye; kolda **B**) | şeridin başına döner (yalnız yerdeyken); **E** bunu artık yapmaz |
| **Yukarı ok** (kolda yön tuşu yukarı) | kamera 21 m ↔ 15 m |
| **T** (kolda **View**) | titreşim sayfası (aşama 0) |
| **F1** | canlı sayılar (kuklanın kutusu, sayaçlar, seçili ayarlar) |
| **F5** | `feel.json` dosyasını yeniden okur |

Gerisini oynayarak bul. Ölüm, ceza, puan yok.

**Kayıt:** laboratuvar yaptığın her şeyi `Saved\SunturnFeel_<tarih>.txt` dosyasına yazar (10 saniyede
bir ve çıkarken: Esc, pencereyi kapatmak). Bu dosyalar küçüktür; bize gönder: Linux tarafında oturum
yeniden oynatılır ve ölçülür.

**F5:** `Content\Sunturn\Data\feel.json` dosyasındaki sayılar Not Defteri ile değiştirilip kaydedilir,
laboratuvarda F5'e basılır: yeni sayılar hemen geçer. Yanlış bir yazım reddedilir ve eski sayılar kalır.
Kod hiçbir zaman değiştirilmez. (Bunu yardımcı yapar; ne değiştirileceği onun brifindedir.)

Elle başlatmak istersen:
`"<motor klasörü>\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Sunturn\Sunturn\Sunturn.uproject" -game -fullscreen -SunturnProbeFile=probe_feel`

### 13b. Aşama B (28 Kasım 2026'dan beri)

Laboratuvar artık **şeridin ikinci bölümünün başında** açılır; birinci bölüm hâlâ solda, oraya da
gidilebilir. **R**'ye uzun basmak (kolda **B**) seni açıldığın yere geri götürür. Üç tuş eklendi. Ne yaptıklarını
burada yazmıyoruz: sahibin onları kendi bulup bulmadığını ölçüyoruz.

| Tuş | Kolda |
|---|---|
| **sol fare tuşu** (J de olur) | **X** |
| **sağ fare tuşu** (F ve K de olur) | **LB** |
| **S** | sol çubuk aşağı |
| **Sol Ctrl** ya da **orta fare tuşu**: S + sol tık, tek tuşta | sol çubuk aşağı + **X** |

**29 Kasım 2026'dan beri tek tuş düzeni** (sahibin isteği): sol el **W A S D** ve çevresinde, sağ el farede.
**W** de Boşluk gibi zıplar. Ekranın sağ altındaki satır artık her tuşun ne yaptığını Türkçe yazar.

Kol takılıysa titreşir; klavyede aynı anlarda kısa bir ışık parlaması ve geçici bir tık sesi olur (asıl
sesler henüz yok). Kayıt aynı yere yazılır
(`Saved\SunturnFeel_<tarih>.txt`); yeni kayıtlar "biçim 2"dir ve Linux tarafında aynı araçla yeniden
oynatılır. Yardımcının brifi: `docs/handoff/briefs/feel_lab_pc_roundB.md`.

**Aşama 0 ve A turları için:** `Hisset.bat A` (bir komut penceresinde, ya da `Hisset.bat` kısayolunun
"Hedef" satırının sonuna ` A` ekleyerek) laboratuvarı eskisi gibi şeridin **başında** ve aşama B'nin
eklemeleri **kapalı** açar. Düz `Hisset.bat` aşama B'dir.

*(English: since phase B the lab opens at the start of the strip's second zone; holding R (about a third of
a second; pad B) returns there, E no longer does. Three keys were added: left mouse / J (pad X), right mouse /
F / K (pad LB), S (stick down); Left Ctrl or the middle mouse button is S + left click on one key. Since
2026-11-29 there is one layout, the left hand on W A S D and round it, the right hand on the mouse (W jumps
like Space), and the line at the bottom right of the screen names what every key does. On purpose this
section does not say what they do: the phase B gate asks whether the owner finds it unprompted. The pad
rumbles; on the keyboard a short flash of light and a stand-in click mark the same moments (the real sounds
do not exist yet). Session records are format 2 and replay natively with `feel_tool replay`.
For rounds 0 and A, `Hisset.bat A` opens the lab as before: at the strip's start, phase B's layer off.)*

*(English: `Hisset.bat` starts the feel lab, a test rig for movement, not the look of the game:
`-game -fullscreen -SunturnProbeFile=probe_feel`; build with `Derle.bat` first; **Esc quits**. Keys: A/D
move (Shift walks), Space jump, Esc quit. Rig keys for the helper: 1 / 2 the first blind choice, 3 / 4 / 5
the second (never named on screen; F1 names them), R held back to the start, Up arrow camera 21/15 m, T the
rumble page, F1 live numbers, F5 reload `feel.json`. By the director's decision this section says nothing
about what the body can do: the phase A gate measures whether the jump is found without instructions.
The session is recorded to `Saved\SunturnFeel_<date>.txt` every 10 s and at quit; send those files. PC
briefs: `docs/handoff/briefs/feel_lab_pc_round0.md`, `feel_lab_pc_roundA.md`, `feel_lab_pc_roundB.md`.)*

---

## 14. Oyunu oynamak: zip yok, tek tık (29 Kasım 2026'dan beri)

- Oyunun en yeni sürümü bilgisayarında hep aynı yerde durur: `C:\Sunturn\Oyun`.
- **Oynamak için `C:\Sunturn\GUNDONDU.bat` dosyasına çift tıkla** (masaüstüne simge koyduysak ona da tıklayabilirsin).
- Her yeni sürümde bu klasörün içi yenisiyle değişir. Senin bir şey indirmen, zip açman, eskiyi silmen gerekmez.
- Oyun açıkken yeni sürüm kurulmaz; oyunu kapatınca kurulur.
- Kapatmak için: Esc (ya da Alt+F4).
- Zip yalnızca oyunu bir arkadaşına göndermek istediğinde hazırlanır; sen istemedikçe yapılmaz.

## English summary

- Purpose: build and run the Sunturn **shell probe** (a calibration test scene, not the game) on
  Windows 11. The project has **never been compiled by a real Unreal Engine**; a failed first
  build is expected and only needs the log sent back.
- Install **UE 5.8** (newest 5.8.x, not "5.9 Preview") via the Epic Games Launcher; untick
  editor debug symbols, engine source and extra target platforms. Default path
  `C:\Program Files\Epic Games\UE_5.8` (on the owner's PC the engine is in
  `D:\Epic Games\UE_5.8`). Visual Studio and the repo can be done while it
  downloads; the build needs both finished. Expect UAC prompts (answer Yes).
- **Visual Studio 2022 17.14+**: workloads Desktop development with C++, Game development with
  C++, .NET desktop development; components MSVC v143 (Latest) and Windows 11 SDK 10.0.22621.0.
- Clone `TradersEntertainment/myfirst2dgame`, branch `claude/quirky-pascal-11u958`, to
  **`C:\Sunturn`** (short ASCII path, not Desktop/Documents/OneDrive). Project folder:
  `C:\Sunturn\Sunturn`.
- Build: double-click `Sunturn\Derle.bat` → `BASARILI` or `HATA`; full log in
  `Saved\Logs\SunturnBuild.log`. It finds the engine via the `UE_DIR` line, the default path,
  the launcher's `LauncherInstalled.dat`, the registry, then `X:\Program Files\Epic Games\UE_5.8`,
  `X:\Epic Games\UE_5.8` and `X:\UE_5.8` on every drive. Alternative: generate VS project files, Development Editor /
  Win64, Build Solution, copy the Output (Build) pane.
- First open: shader compilation plus the automatic Python import; done when the Output Log /
  `Saved\Logs\SunturnSetup.log` shows `Sunturn setup finished: N meshes, M sounds, K errors`.
  Do not press Play before that line (importing during PIE is unverified).
- Play: click into the viewport; A/D walk, Shift hurry, Tab+A/D or wheel turn the hour, F1 overlay,
  F2 quality, F5 reload, F9 report + screenshot, F3 back to lit view. Compare with
  `previews/assets/cal/cal_scene_expected.jpg`: board, axes and cubes only (positions and
  sizes, not lighting); Lale, Lokum, lantern, scenery, fog and clouds are not in that picture.
- Send back: two F9 screenshots (day before walking, night), `Saved\SunturnDiagnostics.txt`,
  `Saved\Logs\SunturnSetup.log`; on build failure `Saved\Logs\SunturnBuild.log`; on crash
  `Saved\Logs\Sunturn.log`.
- Optional: run `claude remote-control` in `C:\Sunturn` (enable = y, spawn mode = 1) and keep the
  window open; after a one-time approval card Claude can start a helper session on the PC that
  builds, fixes and reads logs there. Play and F9 remain manual. The manual route always works.
