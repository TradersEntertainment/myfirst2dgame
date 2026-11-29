# Eşyalar — asa gelişiyor, kıyafet değişiyor, defter doluyor

*Sahibi için kısa özet, 29 Kasım 2026. Ayrıntılı ve bağlayıcı tasarım: `docs/design/ITEMS.md`.*

## Tek cümleyle
Lale'nin bir asası, üstünde bir kıyafeti ve bir (sonra iki) tılsımı var; hepsi bu. Eşya dizmek, çanta düzenlemek
yok. Asa hiç değişmiyor, **büyüyor**: dokuz adımda, her adımı asanın üstünde gözle görülerek.

## Sadelik kuralları
- Üç yuva: asa, kıyafet, tılsım.
- Izgara, ağırlık, yığın, rastgele düşen eşya yok. Her eşya ya dünyada bir yerde duruyor ya da bir kez kazanılıyor.
- Her eşyanın bir adı ve tek cümlelik bir açıklaması var; sayı tablosu yok.
- Her eşya oyunda görünüyor: asada ya da Lale'nin üstünde.
- Hiçbir eşya oyunun kuralını silmiyor: alevin saati her zaman önemli kalıyor.

## Ne kazanıyorsun
- **Köz:** her yakılan fener bir köz; uzun zincirlerde her halka bir köz daha; bir sokağın son feneri yanınca on.
- **Çark:** az bulunur; ulaşması ustalık isteyen yerlerde durur (ilki, o yüksekteki çan). Sokak başına üç-beş tane.

## Asa: üç parça, dokuz adım
| Parça | Adım | Ne yapar |
|---|---|---|
| **Baş** (saat ve fener kafesi) | **Çift Fitil** | Kafes iki alev taşır; iki ayrı saati yanında götürür, hangisinin yanacağını sen seçersin. |
| | **Kurma Kolu** | Saati kurarak taşıdığın alevi bir saat ileri ya da geri alırsın; üç kurma hakkı. |
| | **Her Saatin Kibriti** | Ateşini geri çeviren bir fener, bir kereliğine onu yine de kabul eder; bütün sokak yanınca kibrit geri gelir. |
| **Gövde** | **Uzun Sap** | Biraz daha uzağa yetişirsin. |
| | **Yay Sap** | Sırıkla atlama seni daha yükseğe fırlatır. |
| | **Geçerken Yakan** | Yanan asayla tam hızda koşarken, yanından geçtiğin sönük fener kendiliğinden yanar. |
| **Uç** | **Demir Uç** | Asayı yalnız demire değil, taş kenarlara ve pervazlara da dayayabilirsin. |
| | **Çakmak Ucu** | Uzun bir zincirin sonundaki iniş, çevrendeki alçak şeyleri yakan bir kıvılcım halkası saçar. |
| | **Çan Dili** | Vurduğun çan, zincirini iki kat uzun açık tutar. |

Senin istediğin iki güç burada: **Geçerken Yakan** ve **Her Saatin Kibriti**. İkisine de birer sınır koydum ki
oyun kendini oynamasın: geçerken yanan fener zincire sayılmaz ve yanan bir feneri bozmaz; kibrit bir kereliktir
(yalnız ateşini geri çeviren bir fenerin yanında, durarak çakılır; yanlışlıkla harcanmaz).

Adımları istediğin sırayla alırsın; bir parçada ne kadar çok adımın varsa sıradaki o kadar pahalıdır (ilki bir çark
ve on köz). Tuşlar sol elin altında: **Q** yanan fitili değiştirir; **E**, seni geri çeviren fenerin yanında
kibriti çakar (fener o anda "E: kibrit" diye yazar); fare tekeri saati kurar.

## Kıyafetler: her biri tek bir şeyi değiştirir
| Kıyafet | Ne yapar |
|---|---|
| **Fenerci Paltosu** (uzun yeşil palto) | Hiçbir şey; kendi paltosu. |
| **Kısa Ceket** | Havada daha çok yön verirsin. |
| **Yelek** | Vuruş ve atlama hızını kesmez. |
| **Kuşaklı Kaftan** | Başlık kapalıyken daha hızlı koşar, ateşi sessizce alırsın. |
| **Dedenin Paltosu** | Zincirin daha uzun açık kalır; biraz daha yavaş koşarsın. |

Üçüncü turda ürettiğimiz dört figür aynı kadının dört kıyafeti; şimdiki Lale ile birlikte gardırop onlar.

## Tılsımlar: küçük, tek cümlelik
- **Sabah Camı:** görünen her alev saatini küçük bir kadranla gösterir; her fener de kabul ettiği saatleri.
- **Lokum'un Çıngırağı:** arkadaşın, gereken saati taşıyan fenerin altına gidip oturur.
- **Usta'nın Yüzüğü:** zincirin ilk halkası iki kat köz verir.
- **Kör Fitil:** kapalı başlık son saatini bir alış daha saklar.
- **Gece Yağı:** senin yaktığın feneri, geçerken yanan başka bir saat bozamaz.

## Tek ekran: defter
Tab ile açılır. Dört sayfa: **Asa**, **Üstüm**, **Tılsımlar**, **Sokaklar**. A / D sayfa çevirir, W / S seçer,
sol tık giyer ya da alır, sağ tık kapatır. Sol el WASD'den, sağ el fareden kalkmaz.

## Seni oyunda tutacak olan
Bir zincir hemen köz verir; köz ve bir çark, asanın bir sonraki adımını bir saat içinde getirir; o adım daha önce
ulaşamadığın bir yeri açar ve sıradaki çark oradadır; sokağın sayfası neyin hâlâ karanlık olduğunu gösterir; sokağın
mührü bir kıyafet verir. Zamanlayıcı, günlük görev, şans yok: bir sonraki şey hep görünürde ve hep sana bağlı.

## Sıra
1. **Önce deneme sahasında, elimizdekilerle:** köz ve dört çark (yüksekteki çan, sokağın mührü, sırıkla ulaşılan
   bir yer, altı halkalık bir zincir), çalışan dört şey (Geçerken Yakan, Çift Fitil, Her Saatin Kibriti, Sabah
   Camı), Tab'da düz yazılı bir defter sayfası.
2. **Sonra görünür hâli:** asanın dokuz parçası, gardırop, çizilmiş defter sayfaları.
3. **Sonra kalıcılık:** kayıt, sokak sayfaları, mühürler.

## Senden isteyeceklerim (ilk adım oynanır olunca, bir kerede)
İsimler hoşuna gidiyor mu; hangi kıyafetleri önce istersin; asanın parçaları ve iskeleti olmayan kıyafetler için
birkaç Tripo üretimi.
