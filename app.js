(() => {
  const DEFAULT_DOWNLOAD = {
    version: "v0.2 · M6.6",
    filename: "Gundondu_Win64.zip",
    sizeMb: 703,
    unpackedMb: 820,
    downloadUrl: "https://github.com/TradersEntertainment/myfirst2dgame/releases/latest/download/Gundondu_Win64.zip",
    releasesUrl: "https://github.com/TradersEntertainment/myfirst2dgame/releases"
  };

  let downloadCfg = { ...DEFAULT_DOWNLOAD };

  const I18N = {
    tr: {
      pageTitle: "Gündöndü · Sunturn — Windows PC İndir & Oyna",
      "nav.download": "İndir & Kur",
      "nav.seam": "Zaman Dikişi",
      "nav.mechanics": "Saat Büyüsü",
      "nav.countries": "5 Ülke",
      "nav.journal": "Tuşlar",
      "nav.cta": "İndir",
      "hero.kicker": "UNREAL ENGINE 5.8 · LUMEN GI · v0.2 (M6.6) · WINDOWS PC",
      "hero.quote": "“Dedem kasabanın saatini kurardı.”",
      "hero.lead": "Saatli’nin saati 05:17’de durdu. Beş ülkede el boyaması kasabaların kalbindeki <strong>Zaman Dikişlerini</strong> saat büyülerinle yar, donmuş anı odalarına adım at ve her fenerin ateşini yeniden uyandır.",
      "hero.ctaDownload": "Windows İçin İndir (703 MB)",
      "hero.ctaSeam": "Zaman Dikişini Dene",
      "hero.pill1": "5 Oynanabilir Ülke",
      "hero.pill2": "Saat Büyüsü & 10 Anı Odası",
      "hero.pill3": "Kurulum Yok · Çıkar & Oyna",
      "hero.pill4": "Windows 10/11 · Oyun İçi Gerçek Kareler",
      "hero.scroll": "İndir & Kur",
      "dl.eyebrow": "WINDOWS PC · ÜCRETSİZ DENEME SÜRÜMÜ",
      "dl.title": "3 Adımda Hemen İndir ve Oyna",
      "dl.sub": "Ek program, hesap veya kurulum sihirbazı gerekmez. Tek zip dosyasını indir, klasöre çıkar ve <strong>Sunturn.exe</strong> dosyasına çift tıkla.",
      "dl.btnLabel": "Gundondu_Win64.zip İndir",
      "dl.btnSub": "703 MB · Tek Zip · Kurulumsuz",
      "dl.fallback": "İndirme başlamazsa Sürümler sayfasını aç ↗",
      "dl.controlsJump": "Tuşları gör ↓",
      "dl.mobileNotice": "Telefondan bakıyorsan: Gündöndü bir Windows PC oyunudur. İndirmek için bu sayfayı bilgisayarında aç.",
      "dl.step1Title": "Zip Dosyasını İndir",
      "dl.step1Desc": "Yukarıdaki sarı butona bas ve <code>Gundondu_Win64.zip</code> dosyasının inmesini bekle (~703 MB).",
      "dl.step2Title": "Klasöre Çıkar (Önemli!)",
      "dl.step2Desc": "İnen zip dosyasına <strong>sağ tıkla → Tümünü Ayıkla</strong> (Extract All) de. <em>Zip içinden direkt açma, önce klasöre çıkar.</em>",
      "dl.step3Title": "Sunturn.exe’ye Çift Tıkla",
      "dl.step3Desc": "Çıkan <code>Gundondu</code> klasöründeki <strong><code>Sunturn.exe</code></strong> dosyasına çift tıkla — oyun doğrudan açılır!",
      "dl.warnTitle": "Windows “Bilgisayarınızı korudu” uyarısı verirse ne yapmalı?",
      "dl.warnText": "Bağımsız ve imzasız bir oyun olduğu için Windows ilk açılışta uyarabilir — tamamen normaldir. Çıkan pencerede <strong>“Ek bilgi”</strong> → <strong>“Yine de çalıştır”</strong> (More info → Run anyway) de. “Gerekli bileşenler kurulsun mu?” derse <strong>Evet</strong>’e bas. Hiç açılmazsa klasördeki <code>Engine\\Extras\\Redist\\en-us\\vc_redist.x64.exe</code> dosyasını bir kez çalıştır.",
      "dl.reqOsLabel": "SİSTEM",
      "dl.reqGpuLabel": "EKRAN KARTI",
      "dl.reqGpuVal": "DirectX 12 Destekli GPU",
      "dl.reqDiskLabel": "DİSK ALANI",
      "dl.reqDiskVal": "~820 MB (çıkarılmış)",
      "dl.reqCtrlLabel": "KONTROL",
      "dl.reqCtrlVal": "Klavye + Fare veya Gamepad",
      "seam.eyebrow": "İMZA MEKANİK · İNTERAKTİF ÖNİZLEME",
      "seam.title": "Zaman Dikişi: Arka Planı İkiye Ayır",
      "seam.sub": "2D bir sokak düzleminde yürürken arka plandaki 3D binaları altın <strong>Zaman Dikişi</strong> boyunca saat büyünle ikiye yarabilirsin. Altın tutamacı sürükle — ya da aşağıdaki ülkelerden birini seçip evi kendin aç.",
      "tabs.c0": "I · Saatli",
      "tabs.c1": "II · Kapadokya",
      "tabs.c2": "III · Kyoto",
      "tabs.c3": "IV · Prag",
      "tabs.c4": "V · Kuzey",
      "seam.tagClosed": "Kapalı · Şimdiki Zaman",
      "seam.tagParted": "Yarılmış · Anı Odası + Zaman Köprüsü",
      "seam.animateBtn": "Dikişi Arala",
      "seam.animateCloseBtn": "Dikişi Kapat",
      "seam.zoomBtn": "Tam Ekran İncele",
      "depth.pill": "Anı Odası · Hikaye & Z-Derinliği",
      "depth.eyebrow": "SAAT BÜYÜSÜ · FENER IŞIĞI · ANI ODALARI",
      "depth.title": "Işıktan Güç Al, Zamanı Yar",
      "depth.lead": "Karanlıkta <strong>6 Zemberek</strong> büyünle dikkatli savaş; sokak fenerlerini yaktıkça ışığın içinde <strong>sınırsız güç ve +%35 hasar</strong> kazan. Altın <strong>Zaman Dikişine</strong> büyü vurarak binaları yar ve 3D anı odalarına adım at.",
      "depth.p1Title": "Saat İç Parçaları & Bumerang Işınlanma",
      "depth.p1Text": "Sol tıkla parlayan dişli, yay ve akrep yaylımı fırlat; sağ tıkla dev pirinç çark gönderip havadayken çarkın konumuna ışınlan.",
      "depth.p2Title": "Fener Işığıyla Güçlenen Zemberek",
      "depth.p2Text": "Sabah mavisi, öğle altını, akşam kehribarı… Fenerleri uyandırıp ışığın çevresinde Zemberek gücünü anında doldur, kalkanla saldırıları geri yansıt.",
      "depth.p3Title": "Anı Odaları, Lokum & 10 Hatıra",
      "depth.p3Text": "Her anı odasında dedenin bıraktığı hikaye ve hatıra çanı bekler. Kabuğunda fener taşıyan kaplumbağa Lokum karanlıkta yolunu aydınlatır.",
      "combat.eyebrow": "CANLI OYUN İÇİ KARELER · v0.2 (M6.6)",
      "combat.title": "Saat Büyüleri İş Başında",
      "combat.c1Title": "Saat Parçaları Yaylımı",
      "combat.c1Key": "Sol Tık · Fener Işığında Sınırsız",
      "combat.c2Title": "Bumerang Çark & Işınlan",
      "combat.c2Key": "Sağ Tık × 2 · Anlık Konum Değiştir",
      "combat.c3Title": "Saat Kalkanı (Parry)",
      "combat.c3Key": "E / C · Saldırıları Geri Yansıt",
      "combat.c4Title": "Geniş Sinema Görüşü",
      "combat.c4Key": "Lumen GI · Optimize Akıcı Performans",
      "countries.eyebrow": "BEŞ ÜLKE · BEŞ SAAT MERCEĞİ",
      "countries.title": "Dedenin Yarım Kalan Beş Sözü",
      "countries.sub": "Ege kıyısındaki Saatli’den Kuzey Işıkları altındaki Norveç fiyorduna — her ülkenin kendi el boyaması atmosferi, mimarisi, yerel ses manzarası ve iki adet açılabilir Zaman Dikişi yapısı var.",
      "countries.trySeam": "Dikişi Aç →",
      "c1.region": "EGE KIYISI · İZMİR",
      "c1.title": "Saatli — Duran Saat",
      "c1.desc": "Elli yıl her gün batımında kapısındaki feneri yakan Sabri Efendi’nin kasabası. Tezgahta hâlâ iki bardak çay bekliyor.",
      "c1.chip": "İki Ruh · 12 Fener · 2 Hatıra",
      "c2.region": "ANADOLU ŞAFAĞI",
      "c2.title": "Kapadokya — Balonların Vadisi",
      "c2.desc": "Üç sabah rüzgârın dinmesini beklediler; Hıdır ona kendi diktiği ikinci çift eldiveni verdi. “Bir sabah dönerim,” demişti dedem.",
      "c2.chip": "Anı Odası · 13 Fener · 2 Hatıra",
      "c3.region": "JAPONYA · ARASHIYAMA",
      "c3.title": "Kyoto — Bin Kapı",
      "c3.desc": "Dağ tapınağındaki tütsü saati ay doğmadan beş dakika önce çalar. Shōkei kırk yıldır gülümseyerek bekliyor.",
      "c3.chip": "Anı Odası · 12 Fener · 2 Hatıra",
      "c4.region": "AVRUPA · VLTAVA KANALI",
      "c4.title": "Prag — Su ve Saat Şehri",
      "c4.desc": "Vltava kıyısında dört komşuyla tek masada geçen koca bir kış… Astronomik Saat Kulesi altında dört saatin ateşini birleştir.",
      "c4.chip": "Anı Odası · 13 Fener · 2 Hatıra",
      "c5.region": "KUZEY DENİZİ · FİYORT",
      "c5.title": "Kuzey — Kuzey Işıkları Feneri",
      "c5.desc": "Güneşin bir ay doğmadığı buzlu fiyortta Signe, dedemin bıraktığı pirinç fener merceğini kırk yıldır saklıyor. Aurora yeşiliyle altını birleştir ki beş ülkenin saati birlikte çalsın.",
      "c5.chip": "Final Bölümü · 13 Fener · 2 Hatıra",
      "journal.eyebrow": "OYUN İÇİ DEFTER & TUŞLAR",
      "journal.title": "Sabri Efendi’nin Saat Defteri",
      "journal.quote": "“Ateş, yakıldığı saati unutmaz.”",
      "journal.text": "Oyun içinde <kbd>Tab</kbd> (veya <kbd>B</kbd>) tuşuyla açılan el yazması <strong>Saat Defteri</strong>; her ülkenin hatırasını, beşli pirinç usturlap merceklerini, toplanan <strong>10 Zaman Hatırasını</strong> ve ülkeler arası anında geçiş atlasını bir arada tutar.",
      "journal.controlsTitle": "Güncel Tuşlar (Klavye + Fare)",
      "ctrl.move": "Koş (veya Ok Tuşları)",
      "ctrl.jumpKey": "<kbd>Boşluk</kbd> × 2",
      "ctrl.jump": "Zıpla & Çift Zıpla",
      "ctrl.dash": "Hızlı Atılma (Dash)",
      "ctrl.lmbKey": "Sol Tık / <kbd>J</kbd>",
      "ctrl.lmb": "Saat Parçaları Büyüsü · Fener Yak · Zaman Dikişi Yar",
      "ctrl.rmbKey": "Sağ Tık / <kbd>K</kbd>",
      "ctrl.rmb": "Dev Bumerang Çark · Tekrar Bas: Çarka Işınlan",
      "ctrl.shield": "Anı Odasına Gir/Çık · Saat Kalkanı (Parry)",
      "ctrl.healWave": "Basılı Tut: Şifa · R: 05:17 Saat Portalı",
      "ctrl.qmn": "Lokum · Harita · Saat Defteri · Sonraki Ülke",
      "journal.shot1": "Saat Defteri · Oyun İçi",
      "journal.shot2": "Win64 Shipping (v0.2 · M6.6) · Canlı",
      "tech.engineLabel": "MOTOR & IŞIK",
      "tech.archLabel": "MİMARİ",
      "tech.archVal": "Taşınabilir C++20 Çekirdek · 120 Hz Fizik",
      "tech.artLabel": "GÖRSEL DİL",
      "tech.artVal": "2K El Boyaması PBR + Çok Düzlemli Derinlik",
      "tech.platformLabel": "PLATFORM",
      "footer.note": "Geliştirme aşamasında bağımsız 2.5D macera oyunu. Tüm ekran görüntüleri doğrudan Unreal Engine 5.8 Lumen oyun içi görüntüleridir.",
      "footer.download": "İndir",
      "footer.top": "Yukarı ↑"
    },
    en: {
      pageTitle: "Sunturn · Gündöndü — Download & Play for Windows PC",
      "nav.download": "Download",
      "nav.seam": "Time-Seam",
      "nav.mechanics": "Clock Magic",
      "nav.countries": "5 Countries",
      "nav.journal": "Controls",
      "nav.cta": "Download",
      "hero.kicker": "UNREAL ENGINE 5.8 · LUMEN GI · v0.2 (M6.6) · WINDOWS PC",
      "hero.quote": "“My grandfather used to wind the town clock.”",
      "hero.lead": "Saatli’s clock froze at 05:17. Across five hand-painted countries, split 3D buildings along glowing <strong>Time-Seams</strong> with clockwork magic, step inside frozen memory rooms, and rekindle every lantern’s flame.",
      "hero.ctaDownload": "Download for Windows (703 MB)",
      "hero.ctaSeam": "Try the Time-Seam",
      "hero.pill1": "5 Playable Countries",
      "hero.pill2": "Clockwork Magic & 10 Memory Rooms",
      "hero.pill3": "No Installer · Extract & Play",
      "hero.pill4": "Windows 10/11 · Real In-Engine Stills",
      "hero.scroll": "Download",
      "dl.eyebrow": "WINDOWS PC · FREE PLAYABLE BUILD",
      "dl.title": "Download & Play in 3 Easy Steps",
      "dl.sub": "No launcher, no account, and no installer wizard. Download one zip file, extract it to a folder, and double-click <strong>Sunturn.exe</strong>.",
      "dl.btnLabel": "Download Gundondu_Win64.zip",
      "dl.btnSub": "703 MB · Single Zip · Portable",
      "dl.fallback": "If download doesn’t start, open Releases page ↗",
      "dl.controlsJump": "View controls ↓",
      "dl.mobileNotice": "Viewing on mobile? Sunturn is a Windows PC game — open this link on your PC to download and play.",
      "dl.step1Title": "Download the Zip",
      "dl.step1Desc": "Click the gold button above and wait for <code>Gundondu_Win64.zip</code> to finish downloading (~703 MB).",
      "dl.step2Title": "Extract All (Important!)",
      "dl.step2Desc": "Right-click the downloaded zip → <strong>Extract All</strong>. <em>Don’t launch from inside the zip archive — extract it first.</em>",
      "dl.step3Title": "Double-Click Sunturn.exe",
      "dl.step3Desc": "Open the extracted <code>Gundondu</code> folder and double-click <strong><code>Sunturn.exe</code></strong> — you’re in!",
      "dl.warnTitle": "What if Windows shows “Windows protected your PC”?",
      "dl.warnText": "Because this is an unsigned indie build, Windows SmartScreen may ask on first launch — this is normal. Click <strong>“More info”</strong> → <strong>“Run anyway”</strong>. If asked to install prerequisites, click <strong>Yes</strong>. If the game doesn’t start, run <code>Engine\\Extras\\Redist\\en-us\\vc_redist.x64.exe</code> once.",
      "dl.reqOsLabel": "SYSTEM",
      "dl.reqGpuLabel": "GRAPHICS",
      "dl.reqGpuVal": "DirectX 12 Compatible GPU",
      "dl.reqDiskLabel": "DISK SPACE",
      "dl.reqDiskVal": "~820 MB (extracted)",
      "dl.reqCtrlLabel": "CONTROLS",
      "dl.reqCtrlVal": "Keyboard + Mouse or Gamepad",
      "seam.eyebrow": "SIGNATURE MECHANIC · INTERACTIVE PREVIEW",
      "seam.title": "The Time-Seam: Split the Background Open",
      "seam.sub": "While walking a 2D promenade, split background 3D buildings straight down their gilded <strong>Time-Seam</strong> with your clockwork spell. Drag the brass handle — or pick any of the five countries below.",
      "tabs.c0": "I · Saatli",
      "tabs.c1": "II · Cappadocia",
      "tabs.c2": "III · Kyoto",
      "tabs.c3": "IV · Prague",
      "tabs.c4": "V · North",
      "seam.tagClosed": "Closed · Present Day",
      "seam.tagParted": "Parted · Memory Room + Light-Bridge",
      "seam.animateBtn": "Part the Seam",
      "seam.animateCloseBtn": "Close the Seam",
      "seam.zoomBtn": "View Fullscreen",
      "depth.pill": "Memory Room · Story & Z-Depth",
      "depth.eyebrow": "CLOCKWORK MAGIC · LANTERN POWER · MEMORY ROOMS",
      "depth.title": "Draw Power from Light, Split Time Open",
      "depth.lead": "In the dark, spend your <strong>6 Zemberek</strong> charges wisely; light streetlamps to gain <strong>unlimited spells and +35% damage</strong> inside their warm glow. Strike golden <strong>Time-Seams</strong> to rift buildings open and step inside.",
      "depth.p1Title": "Clockwork Barrage & Boomerang Warp",
      "depth.p1Text": "Left-click to launch glowing gears, coiled springs, and clock hands; right-click to throw a giant brass gear and blink straight to it mid-flight.",
      "depth.p2Title": "Lantern-Powered Zemberek Loop",
      "depth.p2Text": "Morning blue, noon gold, dusk amber… kindle streetlamps to supercharge your spells inside their light and deflect attacks with the Clock Shield.",
      "depth.p3Title": "Memory Rooms, Lokum & 10 Relics",
      "depth.p3Text": "Inside every parted memory room waits Grandfather’s story and a bronze Memory Bell. Your tortoise companion Lokum lights the dark beside you.",
      "combat.eyebrow": "LIVE IN-ENGINE CAPTURES · v0.2 (M6.6)",
      "combat.title": "Clockwork Spells in Action",
      "combat.c1Title": "Clockwork Internals Barrage",
      "combat.c1Key": "Left Click · Unlimited in Lantern Light",
      "combat.c2Title": "Boomerang Gear & Warp",
      "combat.c2Key": "Right Click × 2 · Blink to the Gear",
      "combat.c3Title": "Twin Clock Shield (Parry)",
      "combat.c3Key": "E / C · Deflect Enemy Attacks",
      "combat.c4Title": "Wide Cinema Framing",
      "combat.c4Key": "Lumen GI · Tuned Smooth Performance",
      "countries.eyebrow": "FIVE COUNTRIES · FIVE ASTROLABE LENSES",
      "countries.title": "Five Unkept Promises Across the World",
      "countries.sub": "From sunlit Aegean Saatli to a Norwegian fjord under the Aurora Borealis — every country features its own painted panorama, architecture, regional soundscape, and two splittable Time-Seam landmarks.",
      "countries.trySeam": "Open Seam →",
      "c1.region": "AEGEAN COAST · TURKEY",
      "c1.title": "Saatli — The Stopped Clock",
      "c1.desc": "Grandfather Sabri Efendi lit the lantern outside his door every sunset for fifty years. Two glasses of tea still sit warm on the workbench.",
      "c1.chip": "Two Souls · 12 Lamps · 2 Relics",
      "c2.region": "ANATOLIAN DAWN · TURKEY",
      "c2.title": "Cappadocia — Valley of Balloons",
      "c2.desc": "They waited three mornings for the wind to calm; Hıdır gave him a second pair of hand-stitched gloves. “I’ll return one morning,” Grandfather promised.",
      "c2.chip": "Memory Room · 13 Lamps · 2 Relics",
      "c3.region": "JAPAN · ARASHIYAMA",
      "c3.title": "Kyoto — Thousand Gates",
      "c3.desc": "The mountain temple’s incense clock chimes five minutes before moonrise. Shōkei has waited forty years with a gentle smile.",
      "c3.chip": "Memory Room · 12 Lamps · 2 Relics",
      "c4.region": "EUROPE · VLTAVA CANAL",
      "c4.title": "Prague — City of Water & Clocks",
      "c4.desc": "A long winter shared at one table with four neighbors along the Vltava… unite all four hour-flames beneath the Astronomical Clock.",
      "c4.chip": "Memory Room · 13 Lamps · 2 Relics",
      "c5.region": "NORTHERN SEA · FJORD",
      "c5.title": "North — Northern Lights Lighthouse",
      "c5.desc": "In a snowy fjord where the sun sleeps for a month, Signe has guarded Grandfather’s brass lighthouse lens for forty years. Unite Aurora emerald and solar gold to bring every clock home.",
      "c5.chip": "Finale · 13 Lamps · 2 Relics",
      "journal.eyebrow": "IN-GAME LEDGER & CONTROLS",
      "journal.title": "Sabri Efendi’s Book of Hours",
      "journal.quote": "“Fire does not forget the hour it was lit.”",
      "journal.text": "Press <kbd>Tab</kbd> (or <kbd>B</kbd>) at any moment to open the illustrated <strong>Book of Hours</strong> — holding Grandfather’s handwritten notes, the five-lens brass astrolabe, your <strong>10 Time Relics</strong>, and instant travel across all five countries.",
      "journal.controlsTitle": "Controls (Keyboard + Mouse)",
      "ctrl.move": "Run (or Arrow Keys)",
      "ctrl.jumpKey": "<kbd>Space</kbd> × 2",
      "ctrl.jump": "Jump & Double-Jump",
      "ctrl.dash": "Quick Dash",
      "ctrl.lmbKey": "Left Click / <kbd>J</kbd>",
      "ctrl.lmb": "Clockwork Barrage · Kindle Lamp · Split Time-Seam",
      "ctrl.rmbKey": "Right Click / <kbd>K</kbd>",
      "ctrl.rmb": "Giant Boomerang Gear · Press Again to Warp",
      "ctrl.shield": "Enter/Exit Memory Room · Clock Shield (Parry)",
      "ctrl.healWave": "Hold F: Heal · R: 05:17 Clock Portal",
      "ctrl.qmn": "Lokum · Map · Book of Hours · Next Country",
      "journal.shot1": "Book of Hours · In-Game",
      "journal.shot2": "Win64 Shipping (v0.2 · M6.6) · Live",
      "tech.engineLabel": "ENGINE & LIGHTING",
      "tech.archLabel": "ARCHITECTURE",
      "tech.archVal": "Portable C++20 Core · 120 Hz Physics",
      "tech.artLabel": "VISUAL CRAFT",
      "tech.artVal": "2K Hand-Painted PBR + Multi-Plane Depth",
      "tech.platformLabel": "PLATFORM",
      "footer.note": "Independent 2.5D adventure game in active development. All screenshots are captured directly in-engine using Unreal Engine 5.8 Lumen.",
      "footer.download": "Download",
      "footer.top": "Back to top ↑"
    }
  };

  const SEAMS = [
    {
      closed: "assets/ch1_closed.jpg",
      parted: "assets/ch1_parted.jpg",
      tr: {
        hour: "18:47 · Akşam Ruhu",
        relic: "Zaman Hatırası: İki Bardak Çay",
        title: "Dedenin Atölyesi — İki Ruh",
        desc: "Dış cephe kasabanın donduğu 05:17 sabah kabuğudur. Altın dikiş aralandığında Sabri Efendi’nin son akşamı açılır; dönen pirinç çarkların ışığı batıdaki uçurumun üstünde yürünür bir Zaman Köprüsü kurar."
      },
      en: {
        hour: "18:47 · Evening Soul",
        relic: "Time Relic: Two Glasses of Tea",
        title: "Grandfather’s Workshop — Two Souls",
        desc: "Its facade is frozen inside Saatli’s 05:17 morning shell. Parting the golden Time-Seam reveals Sabri Efendi’s final 18:47 evening, spilling warm clockwork light that bridges the broken chasm."
      }
    },
    {
      closed: "assets/ch2_closed.jpg",
      parted: "assets/ch2_parted.jpg",
      tr: {
        hour: "1946 Şafak · Anı Odası",
        relic: "Zaman Hatırası: İkinci Çift Eldiven",
        title: "Hıdır’ın Balon Odası — Donmuş Şafak",
        desc: "Peribacası ikiye açıldığında Hıdır’ın 1946 şafağında balon diktiği mumlu oda belirir. İçeriden taşan altın ışık vadi boğazında Zaman Köprüsü örer."
      },
      en: {
        hour: "1946 Dawn · Memory Room",
        relic: "Time Relic: Second Pair of Gloves",
        title: "Hıdır’s Balloon Room — Frozen Dawn",
        desc: "Splitting the sculpted fairy chimney unveils Hıdır’s candlelit 1946 dawn workshop; escaping golden light weaves a walkable Time-Bridge across the canyon gorge."
      }
    },
    {
      closed: "assets/ch3_closed.jpg",
      parted: "assets/ch3_parted.jpg",
      tr: {
        hour: "Dolunay · Anı Odası",
        relic: "Zaman Hatırası: Tütsü Saati Külü",
        title: "Shōkei’nin Tütsü Tapınağı — Dolunay",
        desc: "Kırmızı Rōmon kapı evinin Zaman Dikişi aralandığında kırk yıl önceki dolunay tütsü odası açılır; şelale uçurumunun üstünde altın bir geçit belirir."
      },
      en: {
        hour: "Full Moon · Memory Room",
        relic: "Time Relic: Incense Clock Ash",
        title: "Shōkei’s Incense Temple — Full Moon",
        desc: "Parting the crimson Rōmon gatehouse unveils the full-moon incense chamber from forty years ago, summoning a golden crossing over the ravine."
      }
    },
    {
      closed: "assets/ch4_closed.jpg",
      parted: "assets/ch4_parted.jpg",
      tr: {
        hour: "Kış Akşamı · Anı Odası",
        relic: "Zaman Hatırası: Tek Masada Dört Fincan",
        title: "Dört Komşunun Odası — Vltava Palazzosu",
        desc: "Gotik üçlü pencereli palazzo tiyatro sahnesi gibi ikiye açılır; dört komşunun bir kış boyu saat kurduğu sıcak odanın ışığı Vltava kanalını köprüler."
      },
      en: {
        hour: "Winter Evening · Memory Room",
        relic: "Time Relic: Four Cups at One Table",
        title: "Four Neighbors’ Room — Vltava Palazzo",
        desc: "The gothic canal palazzo swings open like a stage diorama, projecting warm winter hearth-light into a bridge across the rose-gold Vltava waters."
      }
    },
    {
      closed: "assets/ch5_closed.jpg",
      parted: "assets/ch5_parted.jpg",
      tr: {
        hour: "Fırtına Gecesi · Anı Odası",
        relic: "Zaman Hatırası: Kuzey Yıldızı Pusulası",
        title: "Fiyort Kayıkhanesi — Aurora Altında",
        desc: "Karlı kırmızı kayıkhanenin Zaman Dikişi açıldığında kırk yıl önceki fırtına gecesinin sıcak ocak ışığı buzlu fiyort geçidinde altın bir köprü kurar."
      },
      en: {
        hour: "Storm Night · Memory Room",
        relic: "Time Relic: North Star Compass",
        title: "Fjord Boathouse — Under the Aurora",
        desc: "Opening the snow-rimmed Nordic boathouse releases the warm hearth-light of that stormy night forty years ago, bridging the icy fjord inlet."
      }
    }
  ];

  let currentLang = localStorage.getItem("sunturn_lang") === "en" ? "en" : "tr";
  let activeCountry = 0;
  let splitPct = 52;
  let animRaf = 0;

  const stage = document.getElementById("compare-stage");
  const clipEl = document.getElementById("compare-clip");
  const dividerEl = document.getElementById("compare-divider");
  const imgBefore = document.getElementById("img-before");
  const imgAfter = document.getElementById("img-after");
  const hourBadge = document.getElementById("seam-hour-badge");
  const relicBadge = document.getElementById("seam-relic-badge");
  const roomTitle = document.getElementById("seam-room-title");
  const roomDesc = document.getElementById("seam-room-desc");
  const btnAnimate = document.getElementById("btn-animate-seam");
  const btnZoomSeam = document.getElementById("btn-lightbox-seam");
  const btnDownloadZip = document.getElementById("btn-download-zip");
  const btnReleasesPage = document.getElementById("btn-releases-page");
  const dlVersionBadge = document.getElementById("dl-version-badge");
  const tabs = Array.from(document.querySelectorAll(".seam-tab"));
  const langBtns = Array.from(document.querySelectorAll(".lang-btn"));

  function applyDownloadConfig(cfg) {
    downloadCfg = { ...downloadCfg, ...cfg };
    // Optional ?dl=https://... override for quick mirror testing
    try {
      const params = new URLSearchParams(window.location.search);
      const customDl = params.get("dl");
      if (customDl && /^https:\/\//i.test(customDl)) {
        downloadCfg.downloadUrl = customDl;
      }
    } catch (_) {}

    if (btnDownloadZip && downloadCfg.downloadUrl) {
      btnDownloadZip.href = downloadCfg.downloadUrl;
    }
    if (btnReleasesPage && downloadCfg.releasesUrl) {
      btnReleasesPage.href = downloadCfg.releasesUrl;
    }
    if (dlVersionBadge && downloadCfg.version) {
      dlVersionBadge.textContent = downloadCfg.version;
    }
  }

  fetch("download.json", { cache: "no-cache" })
    .then((res) => (res.ok ? res.json() : null))
    .then((data) => {
      if (data && typeof data === "object") applyDownloadConfig(data);
    })
    .catch(() => applyDownloadConfig(DEFAULT_DOWNLOAD));

  function setSplit(pct) {
    splitPct = Math.max(0, Math.min(100, pct));
    clipEl.style.clipPath = `inset(0 ${100 - splitPct}% 0 0)`;
    dividerEl.style.left = `${splitPct}%`;
    stage.setAttribute("aria-valuenow", String(Math.round(splitPct)));
    updateAnimateLabel();
  }

  function updateAnimateLabel() {
    const dict = I18N[currentLang];
    btnAnimate.textContent = splitPct < 25 ? dict["seam.animateCloseBtn"] : dict["seam.animateBtn"];
  }

  function renderSeamMeta() {
    const item = SEAMS[activeCountry];
    const copy = item[currentLang];
    imgBefore.src = item.closed;
    imgAfter.src = item.parted;
    hourBadge.textContent = copy.hour;
    relicBadge.textContent = copy.relic;
    roomTitle.textContent = copy.title;
    roomDesc.textContent = copy.desc;
    tabs.forEach((btn, idx) => {
      const on = idx === activeCountry;
      btn.classList.toggle("is-active", on);
      btn.setAttribute("aria-selected", on ? "true" : "false");
    });
    updateAnimateLabel();
  }

  function applyLang(lang) {
    currentLang = lang === "en" ? "en" : "tr";
    localStorage.setItem("sunturn_lang", currentLang);
    document.documentElement.lang = currentLang;
    const dict = I18N[currentLang];
    document.title = dict.pageTitle;
    document.querySelectorAll("[data-i18n]").forEach((el) => {
      const key = el.getAttribute("data-i18n");
      if (dict[key] !== undefined) {
        el.innerHTML = dict[key];
      }
    });
    langBtns.forEach((btn) => {
      const active = btn.getAttribute("data-lang") === currentLang;
      btn.classList.toggle("is-active", active);
      btn.setAttribute("aria-pressed", active ? "true" : "false");
    });
    renderSeamMeta();
  }

  function animateSplitTo(targetPct, durationMs = 780) {
    cancelAnimationFrame(animRaf);
    const startPct = splitPct;
    const startTime = performance.now();
    const tick = (now) => {
      const t = Math.min(1, (now - startTime) / durationMs);
      const ease = 1 - Math.pow(1 - t, 3);
      setSplit(startPct + (targetPct - startPct) * ease);
      if (t < 1) {
        animRaf = requestAnimationFrame(tick);
      }
    };
    animRaf = requestAnimationFrame(tick);
  }

  // Pointer & touch dragging on comparison slider
  let dragging = false;
  function updateFromClientX(clientX) {
    const rect = stage.getBoundingClientRect();
    if (rect.width <= 0) return;
    const pct = ((clientX - rect.left) / rect.width) * 100;
    setSplit(pct);
  }

  stage.addEventListener("pointerdown", (e) => {
    cancelAnimationFrame(animRaf);
    dragging = true;
    stage.setPointerCapture(e.pointerId);
    updateFromClientX(e.clientX);
  });
  stage.addEventListener("pointermove", (e) => {
    if (!dragging) return;
    updateFromClientX(e.clientX);
  });
  stage.addEventListener("pointerup", () => { dragging = false; });
  stage.addEventListener("pointercancel", () => { dragging = false; });

  stage.addEventListener("keydown", (e) => {
    if (e.key === "ArrowLeft") { e.preventDefault(); setSplit(splitPct - 6); }
    else if (e.key === "ArrowRight") { e.preventDefault(); setSplit(splitPct + 6); }
    else if (e.key === "Home") { e.preventDefault(); setSplit(0); }
    else if (e.key === "End") { e.preventDefault(); setSplit(100); }
  });

  tabs.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeCountry = Number(btn.getAttribute("data-country")) || 0;
      renderSeamMeta();
      animateSplitTo(14, 700);
    });
  });

  btnAnimate.addEventListener("click", () => {
    if (splitPct < 25) animateSplitTo(94, 720);
    else animateSplitTo(6, 780);
  });

  document.querySelectorAll("[data-jump-country]").forEach((btn) => {
    btn.addEventListener("click", () => {
      activeCountry = Number(btn.getAttribute("data-jump-country")) || 0;
      renderSeamMeta();
      document.getElementById("seam-lab").scrollIntoView({ behavior: "smooth" });
      setTimeout(() => animateSplitTo(8, 860), 380);
    });
  });

  langBtns.forEach((btn) => {
    btn.addEventListener("click", () => applyLang(btn.getAttribute("data-lang")));
  });

  // Lightbox
  const lightbox = document.getElementById("lightbox");
  const lightboxImg = document.getElementById("lightbox-img");
  const lightboxCap = document.getElementById("lightbox-cap");
  const lightboxClose = document.getElementById("lightbox-close");

  function openLightbox(src, caption) {
    lightboxImg.src = src;
    lightboxImg.alt = caption || "";
    lightboxCap.textContent = caption || "";
    lightbox.hidden = false;
    document.body.style.overflow = "hidden";
    lightboxClose.focus();
  }

  function closeLightbox() {
    lightbox.hidden = true;
    document.body.style.overflow = "";
  }

  document.querySelectorAll(".lightbox-trigger").forEach((el) => {
    el.addEventListener("click", () => {
      const src = el.getAttribute("data-img");
      const cap = el.getAttribute(currentLang === "en" ? "data-caption-en" : "data-caption-tr") || "";
      openLightbox(src, cap);
    });
  });

  btnZoomSeam.addEventListener("click", () => {
    const item = SEAMS[activeCountry];
    const copy = item[currentLang];
    openLightbox(item.parted, `${copy.title} — ${copy.hour} · ${copy.relic}`);
  });

  lightboxClose.addEventListener("click", closeLightbox);
  lightbox.addEventListener("click", (e) => {
    if (e.target === lightbox) closeLightbox();
  });
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && !lightbox.hidden) closeLightbox();
  });

  // Subtle ambient golden lantern fireflies canvas
  const canvas = document.getElementById("motes-canvas");
  const ctx = canvas.getContext("2d");
  const reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  let motes = [];

  function resizeCanvas() {
    canvas.width = window.innerWidth;
    canvas.height = window.innerHeight;
  }

  function initMotes() {
    const count = Math.min(34, Math.max(16, Math.floor(window.innerWidth / 48)));
    motes = Array.from({ length: count }, (_, i) => ({
      x: Math.random() * canvas.width,
      y: Math.random() * canvas.height,
      r: 1.2 + Math.random() * 2.4,
      vx: (Math.random() - 0.5) * 0.22,
      vy: -0.15 - Math.random() * 0.28,
      phase: Math.random() * Math.PI * 2,
      tint: i % 5 === 0 ? "130, 245, 224" : "255, 214, 130"
    }));
  }

  function drawMotes(ts) {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    const t = ts * 0.0012;
    for (const m of motes) {
      m.x += m.vx + Math.sin(t + m.phase) * 0.14;
      m.y += m.vy;
      if (m.y < -12) { m.y = canvas.height + 12; m.x = Math.random() * canvas.width; }
      if (m.x < -12) m.x = canvas.width + 12;
      if (m.x > canvas.width + 12) m.x = -12;
      const alpha = 0.22 + 0.34 * (0.5 + 0.5 * Math.sin(t * 1.9 + m.phase));
      const grad = ctx.createRadialGradient(m.x, m.y, 0, m.x, m.y, m.r * 4.5);
      grad.addColorStop(0, `rgba(${m.tint}, ${alpha})`);
      grad.addColorStop(1, `rgba(${m.tint}, 0)`);
      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.arc(m.x, m.y, m.r * 4.5, 0, Math.PI * 2);
      ctx.fill();
    }
    requestAnimationFrame(drawMotes);
  }

  resizeCanvas();
  window.addEventListener("resize", resizeCanvas);
  if (!reducedMotion && ctx) {
    initMotes();
    requestAnimationFrame(drawMotes);
  }

  // Initialize state
  applyDownloadConfig(DEFAULT_DOWNLOAD);
  setSplit(52);
  applyLang(currentLang);
})();
