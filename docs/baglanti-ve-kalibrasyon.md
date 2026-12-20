# Bağlantı ve Kalibrasyon

## Pinler

| Eleman | Arduino |
|---|---|
| Taban servosu | D3 |
| Omuz servosu | D5 |
| Dirsek servosu | D6 |
| Bilek servosu | D9 |
| Kıskaç servosu | D10 |
| Pot 1–4 (taban, omuz, dirsek, bilek) orta uçları | A0–A3 |
| KAYDET / OYNAT / KISKAÇ / MOD butonları | D2 / D4 / D7 / D8 (diğer uç GND) |

Servo güç hattı: harici 5–6 V kaynağın + ucu bütün servoların kırmızı kablosuna,
− ucu servoların kahverengi kablosuna **ve Arduino GND'ye**. Kaynağın çıkışına 1000 µF kondansatör koy.

## Kalibrasyon adımları

1. Kolları takmadan önce `eklem 90 90 90 90` komutunu gönder (veya boş bir sketch ile hepsini 90°'ye yaz).
2. Kolu bu duruşta monte et:
   - **Taban 90°** → kol ileri (x ekseni) bakıyor
   - **Omuz 90°** → üst kol dik yukarı
   - **Dirsek 90°** → önkol yere paralel, ileri
   - **Bilek 90°** → kıskaç önkol doğrultusunda
3. Ölçüleri cetvelle al ve `Ayarlar.h`'ye yaz:
   - `L1`: zeminden omuz mili merkezine
   - `L2`: omuz mili – dirsek mili
   - `L3`: dirsek mili – bilek mili
   - `L4`: bilek mili – kıskaç parmak ucu
4. Bir eklem ters yöne dönüyorsa `SERVO_YON` değerini `-1` yap.
5. Servo mekanik olarak bir yere dayanıyorsa `SERVO_MIN` / `SERVO_MAX` değerlerini daralt (servo zorlanırsa yanar).
6. Kontrol: masaya bir kâğıt koy, `git 150 0 30` ve `git 150 50 30` gönder, uç noktasını işaretle ve cetvelle ölç.
   Fark 5 mm'den büyükse L değerlerini düzelt.

## Neden "dirsek yukarıda" çözüm?

Aynı noktaya iki farklı dirsek duruşuyla gidilebilir (dirsek yukarıda veya aşağıda).
Masaya çarpmamak için kod hep dirseği yukarıda tutan çözümü seçer (`dirsekYukari = true`).
