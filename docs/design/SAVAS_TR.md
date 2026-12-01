# 1 Aralık yönergesi — yönetmenin kararları (sahip için kısa özet)

Bağlayıcı, ayrıntılı tasarım: `docs/design/REWORK_2026_12.md`. Yönergenin kendisi:
`docs/handoff/briefs/rework_2026_12_order.md`.

## Neyi senin istediğin gibi aynen yapıyoruz
Kamera, ölçek, hareket hissi, 3'lü kombo, yukarı ve aşağı kesme, atılma, karşılama (parry), can + Güneş Enerjisi
(şifa ya da büyü), güve / böcek / karga / elitler, beş boss (can sayıları ve denge barıyla), atölye (asa Sv.1–5,
alev kabı, Lokum kabuğu, 6 tılsım / 3 yuva), Lokum'un dört işi, anı zindanları ve 150–180 m'lik üç katlı bölümler.
Bütün sayılar senin yazdığın gibi; yazmadığın yerleri ben doldurdum (her saldırının hazırlık, vuruş ve toparlanma
süreleri, düşmanların davranışı, fiyatlar).

## Kendi kattıklarım ya da küçük farklar (beğenmezsen söyle)
1. **Düşmanların ne olduğu:** Saatin durduğu yerlerde birikenler bunlar: yanıp bitmiş akşamların **külü**, durmuş
   çarkların **pası**, söndürülmüş fenerlerin **dumanı**. Canlı değiller, kan yok; kesilince **ışık kıvılcımlarına**
   dağılıyorlar. O kıvılcımlar da atölyenin parası. Oyunun yetişkin tonu böyle korunuyor.
2. **Düşman kesmek asanı yakar:** Her düşman bulunduğu yerin saatini taşıyor. Birini kesince ya da darbesini
   karşılayınca, söndürülmüş asan o saatle yanıyor. Savaş, oyunun "ateş yakıldığı saati unutmaz" kuralını besliyor.
3. **Canın küçük alevler olarak görünmesi:** Ekranda kalp ya da sayı yok; alev kabında küçük alevler var.
   Atölyedeki "Alev Kabı" yükseltmesi de bu yüzden bu adı taşıyor.
4. **Karşılama (parry) için ayrı tuş yok:** Düşmanın darbesi tam gelirken vurursan, vuruşun darbeyi karşılıyor.
   Mermileri de aynı vuruşla geri gönderiyorsun.
5. **Tuşlar** (sol el WASD çevresinde, sağ el farede):

   | Ne | Tuş |
   |---|---|
   | Zıpla | Boşluk (W artık zıplatmıyor) |
   | Yukarı kesme | W + sol tık |
   | Pogo | Havada S + sol tık |
   | Kapa / söndür | Sağ tık (eskisi gibi) |
   | Şifa | F'ye basılı tut |
   | Alev Dalgası | R |
   | Atılma | Sol Shift |
   | Lokum | Q |
   | Konuş / gir / çan | E |
   | Atölye | U ya da Tab |

   Laboratuvardaki "başa dön" düğmesi Esc menüsüne taşınıyor: "Son fenere dön".
6. **Lokum'un hücumu bir kaplumbağanın işi:** Lokum kabuğuna çekiliyor, Lale de asasıyla kabuğu ileri
   kaydırıyor. Kabuğun üstündeki pirinç kandilin alevi arkasında iz bırakıyor. Lokum hiçbir zaman yara almıyor.
7. **Ölçek:** Hedef senin söylediğin oran, yani Lale'nin ekran yüksekliğinin yaklaşık %15'i. Lale 0,78 kat
   küçülüyor ve kamera 18,5–20 m'ye açılıyor. Bu ikisi %14'ün altına düşürürse mesafeyi %15'e göre ayarlıyorum.
8. **Eski karakterler:** Hikâyedeki adı olan insanların yarım kalmış gölgeleri ("karaltılar") savaşılan şeyler
   değil. Onlara dokunmuyorum.

## Nerede yapılıyor
Kurallar, düşman yapay zekâsı, boss'lar, atölye ve Lokum buradaki taşınabilir kodda yazılıp test ediliyor.
Unreal'da çizim ve derleme, Lumen kareleri ve paketleme senin bilgisayarında, PC'deki oturumla yapılıyor.
Düşman ve boss modelleri de oradan Tripo ile üretiliyor; kredi harcamadan önce o pencerede senin onayın gerekiyor.
