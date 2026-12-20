# Kinematik – Formüllerin Çıkarılışı

Kol 4 eklemli: taban (z ekseni etrafında), omuz, dirsek, bilek (üçü de yatay eksen etrafında).
Omuz, dirsek ve bilek aynı düşey düzlemde çalıştığı için problem **üstten bakış + yandan bakış** olarak ikiye ayrılır.

## İleri kinematik (açılardan konuma)

Yandan bakışta her parça bir önceki parçanın açısına eklenerek döner:

```
a1 = θ_omuz
a2 = θ_omuz + θ_dirsek
a3 = θ_omuz + θ_dirsek + θ_bilek          (kıskacın yerle yaptığı açı)

r = L2·cos(a1) + L3·cos(a2) + L4·cos(a3)  (yatay uzaklık)
z = L1 + L2·sin(a1) + L3·sin(a2) + L4·sin(a3)
```

Üstten bakışta r uzaklığı taban açısı kadar döner:

```
x = r·cos(θ_taban)
y = r·sin(θ_taban)
```

## Ters kinematik (konumdan açılara)

**1. Taban:** `θ_taban = atan2(y, x)`, `r = √(x² + y²)`

**2. Bilek noktası:** Kıskacın eğimi (φ) bilindiği için uçtan L4 kadar geri gidilir:
```
r_w = r − L4·cos(φ)
z_w = (z − L1) − L4·sin(φ)
```

**3. Dirsek (kosinüs teoremi):** Omuz, dirsek ve bilek bir üçgen oluşturur. Kenarlar L2, L3 ve
omuzdan bileğe uzaklık d = √(r_w² + z_w²):
```
d² = L2² + L3² + 2·L2·L3·cos(θ_dirsek)
cos(θ_dirsek) = D = (r_w² + z_w² − L2² − L3²) / (2·L2·L3)
```
|D| > 1 ise nokta ya çok uzak ya çok yakın: **erişilemez**.
```
θ_dirsek = atan2(−√(1 − D²), D)      (eksi işaret: dirsek yukarıda)
```

**4. Omuz:**
```
θ_omuz = atan2(z_w, r_w) − atan2(L3·sin(θ_dirsek), L2 + L3·cos(θ_dirsek))
```
İlk terim omuzdan bileğe olan doğrunun açısı, ikinci terim üçgenin omuzdaki iç açısı.

**5. Bilek:** Toplam açı φ olmalı:
```
θ_bilek = φ − θ_omuz − θ_dirsek
```

## Doğrulama

`test/test_kinematik.cpp` 2000 rastgele nokta üretir, ters kinematikle açıları bulur, ileri kinematikle
geri hesaplar ve iki noktanın 0.05 mm'den yakın olduğunu kontrol eder.

## Neden atan2, atan değil?

`atan(y/x)` sadece −90° … +90° arası verir ve x = 0'da tanımsızdır. `atan2(y, x)` dört bölgeyi de ayırt eder
(ör. kol arkaya bakıyorsa 180°'yi doğru bulur). Robotikte açı hesabında hep atan2 kullanılır.
