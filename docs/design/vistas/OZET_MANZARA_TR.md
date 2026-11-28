# Manzaralar — sahip için tek sayfa (28 Kasım 2026, gece)

**Bakacağınız resim:** `previews/vistas/manzaralar.jpg` — üç manzara büyük, altlarında birer satır. Eski hâlleri
`*_before.jpg` adıyla duruyor; yan yana koyunca farkı görürsünüz.

## Ne yapıldı
Üç eleştirmen (bir ressam, sizin gözünüzle bakan bir eleştirmen, bir teknik sanatçı) ilk üç manzarayı ve kitabın
taslağını didikledi; 58 bulgu çıktı. Bu gece hepsine karar verildi: çoğu yapıldı, kalanı kitaba kural olarak yazıldı.

- **(a) 05:17, iki saatin gecesi.** Kule artık resmin içinde, tepesi ve çatısıyla gökyüzüne karşı duruyor (kamera
  meydanın üstüne, 12 m'lik bir vince alındı). Kadranı ay ışığında açık renk, akrep ile yelkovan 5:17'de.
  Mahalle tek tek gri kutular değil, iki değerli tek bir kütle: aya bakan yüzler bir ton açık, gerisi koyu; sahur
  pencereleri gruplar hâlinde. 29 Ekim'in işaretleri eklendi: balkonlarda bayraklar, koyun üstünde pastırma
  yazının ılık pusu, ovada bir arabanın farı, koyda yedi lamba teknesi. Mezarlık tepesindeki taze mezarın geçici
  işareti yanlışlıkla **haç** biçimindeydi; düzeltildi: başında ve ayağında birer düz tahta (Müslüman mezarı gibi).
- **(b) Gurup.** Güneş artık turuncu bir pul değil: soluk sarı-beyaz bir disk ve çevresinde ılık bir hale. Deniz
  gökten bir adım koyu ve kıyıya doğru koyulaşıyor; güneşin altında kırık kırık bir parıltı yolu. Lale bir
  "kutu" değil, korkulukta dizini karnına çekmiş oturan bir kadın; güneşe bakıyor. Göz bir tık yükseldi; böylece
  korkuluğun altında kasabanın çatıları görünüyor. **Kırkıncı gün (5 Aralık)** artık 14 Kasım'ın kopyası değil:
  hava soğuk ve berrak, deniz arduvaz rengi, güneş burnun ucundan açık denize batıyor, korkulukta mevlitten çıkmış
  iki kişi, aşağıda her kapının feneri; taşta, Lale'nin elinin yanında tarihsiz son çentik.
- **(c) Berrak sabah.** Teslim edilen resimdeki üç hata (turuncu basamaklı duvar, siyah "köpekbalığı yüzgeçleri",
  gökyüzünü ikiye bölen tel) giderildi. Bacadaki **haç görüntüsü** kaldırıldı: bütün bacalar artık kiremit külahlı
  ya da teneke şapkalı köy bacası. Zeytinlikler sonbahar ormanı gibi sarı değil, gümüş-yeşil; ağaçlar tek tek
  benek değil, öbek öbek; kavaklar 20 Kasım'a uygun olarak çıplak; ovadaki sis gölü kadrajın içinde.
- **Kitap (`docs/design/VISTAS.md`) bağlayıcı oldu.** Yeni kurallar: resim önce dört-beş değerlik bir taslakla
  (notan) başlar; bir karede tek en sert kenar; teğet ve kadrajdan kaçış yasak; açık manzarada gün dikişinde bulut
  zorunlu; deniz gökten koyu; zeytin her ışıkta gümüş-yeşil; çatıda kazara haç, yıldız, hilal biçimi yasak;
  **takvim kanundur** — bir resmin tarihinin olayları resimde yoksa resim teslim edilmez (program bunu artık
  kendisi denetliyor).
- **Motor için en ucuz sağlam yol yazıldı:** her uzak katman bir derinlik ağı ve üç doku; tek güneş (oyunun
  çekirdeğinden), tek hava kanunu; pencereler, tekneler ve yıldızlar ayrı ışık noktaları; katman başına bellek
  yarıya indi (≈ 210 MB).

## Dürüstçe: ne hâlâ eksik
- Bulutlar artık var ama hâlâ silik; "göğün konu olduğu" hissi tam gelmedi. Sıradaki adım elle boyanmış bulut
  kartları.
- Mahalle hâlâ biraz "bilgisayar evi"; fırça izi, sıva-taş farkı, perde ve çatı üstü ayrıntısı sıradaki işte.
- Sis gölünü kahraman yapan batıya bakan ikinci kamera (C-batı) ve bir lodos-yağmur resmi henüz yok.
- En önemlisi: bunların hiçbiri henüz **gerçek motorda** denenmedi. İlk deneme (VP0) için bilgisayarınızdaki
  yardımcıya talimat hazır (`docs/handoff/briefs/vista_pc_round.md`); önce Linux tarafında küçük üç parça
  (katmanın dışa aktarımı, malzeme, karşılaştırma resmi) yapılacak.

## Sıradaki
1. KF1'in (ilk karenin) arka planı bu manzaradan gelecek (`docs/handoff/briefs/vista_kf1_integration.md`).
2. VP0: tek bir katmanın motorda dört saatte ve kayan kamerayla sınanması.
3. Boyanmış bulutlar, boyanmış mahalle, C-batı sis sabahı, lodos günü.

## Sizin kararınız (üç evet/hayır sorusu)
1. **Açık manzaralarda (tepe yokuşu, gurup sekisi, ova kapısı) arka plan biraz daha net olsun mu?** Bugünkü
   kamera ayarı (f/1.4) uzak her şeyi hafifçe flu yapar (film gibi); f/2.8 manzarayı yarı yarıya netleştirir
   (tablo gibi). Sokaklarda değişiklik yok. — **Önerim: Evet**, yalnız açık manzaralarda f/2.8.
2. **Gurup sekisinde göz ayakta duran birinin yüksekliğinde kalsın mı?** Böylece korkuluğun altında kasabanın
   çatıları görünüyor ama Lale'nin başı denize değil ovaya karşı düşüyor. Oturan göz yüksekliğinde başı denize
   karşı düşer, fakat kasaba görünmez, "herhangi bir sahil" olur. — **Önerim: Evet**, ayakta (kasaba görünsün).
3. **Kırkıncı günün gün batımında Lale korkulukta yalnız olmasın mı?** Mevlitten çıkan iki kasabalı, solda
   uzakta, sessizce güneşe bakıyor; kasaba ona eşlik ediyor. Yalnız olursa yas daha çıplak, kalabalıklı olursa
   "bırakma" daha sıcak okunur. — **Önerim: Evet**, iki kişi uzakta, küçük, ona değmeden.
