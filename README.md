# 4 Eksenli Robot Kol – Arduino

Servo motorlu, **ters kinematikli** bir masaüstü robot kol. Kola "şu noktaya git" dersin,
hangi eklemin kaç derece döneceğini kendisi hesaplar. Hareketleri elle öğretip (teach) tekrar oynatabilir.

| Özellik | Açıklama |
|---|---|
| **Ters kinematik** | `git 150 0 80` → kıskaç ucu x=150, y=0, z=80 mm noktasına gider, kıskaç aşağı bakar |
| **İleri kinematik** | Servo açılarından uç noktasının konumunu hesaplar (`konum` komutu) |
| **Erişim ve sınır kontrolü** | Ulaşılamayan veya servo sınırını aşan noktaya gitmez, nedenini yazar |
| **Senkron yumuşak hareket** | Bütün eklemler aynı anda başlar, aynı anda varır; yavaş başlayıp yavaş durur (smoothstep) |
| **Öğret ve tekrarla** | POT modunda 4 potansiyometreyle sür, butonla pozları kaydet, sonra döngüde oynat |
| **Kalıcı kayıt** | 30 poza kadar EEPROM'da saklanır (checksum korumalı) |
| **Bilgisayar araçları** | Python ile kol duruşu ve erişim alanı çizimi, hazır görevler (al-bırak, kare çizme) |

## Malzemeler

| Parça | Adet |
|---|---|
| Arduino Uno | 1 |
| MG996R servo (taban, omuz, dirsek) | 3 |
| SG90 / MG90S servo (bilek, kıskaç) | 2 |
| 4 eksenli kol gövdesi (akrilik / 3B baskı, ör. MeArm benzeri) | 1 |
| 10 kΩ potansiyometre | 4 |
| Buton | 4 |
| **5–6 V, en az 3 A harici güç kaynağı** | 1 |

> Servoları **asla Arduino'nun 5V pininden besleme**. MG996R bir anda 1 A'den fazla çekebilir, Arduino resetlenir
> veya USB portu zarar görür. Harici kaynağın GND'sini Arduino GND'sine bağla.

Bağlantı tablosu ve mekanik ölçüm: [`docs/baglanti-ve-kalibrasyon.md`](docs/baglanti-ve-kalibrasyon.md)

## Dosyalar

```
robot_kol/
├── robot_kol.ino     → modlar (POT, SERİ, OYNAT), seri komutlar, butonlar, EEPROM
├── Ayarlar.h         → pinler, kol ölçüleri (L1–L4), servo merkez/yön/sınırları
├── Kinematik.h/.cpp  → ileri ve ters kinematik, yumuşak geçiş (donanımsız)
├── Hareket.h/.cpp    → 5 servoyu senkron ve bloklamadan hareket ettirme
└── Kayit.h/.cpp      → poz listesi ve checksum
test/                 → 2000 rastgele noktada IK↔FK doğrulaması dahil 12 test
araclar/
├── kinematik.py      → aynı formüllerin Python hali
├── kol_ciz.py        → kolun duruşunu ve erişim alanını çizer
└── kol_kontrol.py    → bilgisayardan kontrol ve hazır görevler (pyserial)
docs/
├── baglanti-ve-kalibrasyon.md
└── kinematik-anlatim.md → formüllerin adım adım çıkarılışı
```

## Kullanım

1. **Önce kalibrasyon** (bkz. docs): Servo kollarını takmadan önce hepsini 90°'ye getir, kolu dik duruşta tak.
   Sonra `Ayarlar.h`'deki L1–L4 ölçülerini kendi koluna göre güncelle.
2. `robot_kol/robot_kol.ino`'yu yükle, Seri Monitör'ü **115200 baud** ve "Yeni satır" ile aç, `yardim` yaz.

### Seri komutlar

| Komut | Örnek | Anlamı |
|---|---|---|
| `git x y z [eğim]` | `git 150 0 80` | Uç noktasını (mm) oraya götür. Eğim varsayılan −90° (aşağı bakar), `0` yatay |
| `eklem a b c d` | `eklem 90 60 110 90` | Servo açılarını doğrudan ver |
| `kiskac ac / kapa / açı` | `kiskac kapa` | Kıskaç |
| `hiz` | `hiz 0.5` | Hareket hızı çarpanı (0.05–3) |
| `kaydet [bekleme]` | `kaydet 10` | Mevcut pozu kaydet, oynatırken 1 sn beklesin |
| `liste` / `sil` | | Kayıtları göster / sil |
| `oynat [tekrar]` | `oynat 3` | Kayıtları 3 kez oynat (boş = sonsuz) |
| `dur` / `ev` | | Durdur / dik duruşa dön |
| `konum` | | Servo açıları ve hesaplanan uç noktası |
| `mod pot` / `mod seri` | | Potansiyometre modu / seri mod |

### Butonlar (POT modu)

| Buton | Kısa basış | Uzun basış |
|---|---|---|
| KAYDET (D2) | Pozu kaydet | Bütün kayıtları sil |
| OYNAT (D4) | Oynat / durdur | – |
| KISKAÇ (D7) | Aç / kapa | – |
| MOD (D8) | POT ↔ SERİ | – |

## Bilgisayar araçları

```bash
pip install matplotlib pyserial
cd araclar
python kol_ciz.py 150 0 80           # bu noktaya giden kolu çiz, servo açılarını yaz
python kol_ciz.py --alan             # erişim alanı haritası
python kol_kontrol.py --dene al-birak  # görevin komutlarını kola göndermeden göster
python kol_kontrol.py COM5 al-birak    # görevi çalıştır
python kol_kontrol.py COM5             # etkileşimli komut satırı
```

`kol_kontrol.py` her görevi göndermeden önce bütün noktaların erişilebilir olduğunu kontrol eder.

## Testler

```bash
cd test && ./testleri_calistir.sh
```
