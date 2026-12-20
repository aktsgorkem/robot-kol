# 4 Eksenli Robot Kol

*[English](README.md)*

Beş servolu, ters kinematikli bir masaüstü robot kol. Ona milimetre cinsinden "şu noktaya git" diyorsun, hangi
eklemin ne kadar döneceğini kendisi hesaplıyor. Potansiyometrelerle elle de sürülebiliyor; pozları kaydedip
tekrar oynatabiliyor. Derste tahtada sadece formül olarak gördüğümüz kinematiği gerçekten anlamak için yazdım.

## Ne yapıyor?

- **Koordinata gidiyor.** `go 150 0 80` kıskaç ucunu x=150, y=0, z=80 mm noktasına, aşağı bakacak şekilde götürüyor.
- **Nerede olduğunu biliyor.** İleri kinematik, o anki servo açılarından uç noktasının konumunu hesaplıyor (`where`).
- **İmkânsız hareketi reddediyor.** Nokta erişim alanının dışındaysa ya da bir servoyu sınırının ötesine
  itecekse kol hareket etmiyor ve nedenini yazıyor.
- **Yumuşak hareket ediyor.** Bütün eklemler aynı anda başlayıp aynı anda varıyor; yavaş başlıyor, yavaş duruyor.
- **Göstererek öğreniyor.** POT modunda dört potansiyometreyle sürüyorsun, butonla pozları kaydediyorsun, sonra
  döngüde oynatıyorsun. 30 poza kadar EEPROM'da checksum ile saklanıyor.
- **Bilgisayardan programlanabiliyor.** Python araçları kolun duruşunu ve erişim alanını çiziyor, al-bırak ya da
  kare çizme gibi hazır görevleri çalıştırıyor.

## Malzemeler

Arduino Uno, üç MG996R servo (taban, omuz, dirsek), iki SG90/MG90S servo (bilek, kıskaç), 4 eksenli bir kol gövdesi
(akrilik ya da 3B baskı, MeArm benzeri), dört 10 kΩ potansiyometre, dört buton ve **ayrı bir 5–6 V, en az 3 A
güç kaynağı**. Servoları asla Arduino'nun 5V pininden besleme: bir MG996R bir amperden fazla çekip kartı
resetleyebilir. Bağlantılar ve kalibrasyon adımları [docs/wiring-and-calibration.md](docs/wiring-and-calibration.md)
dosyasında.

## Çalıştırma

1. Önce kalibrasyon: servo kollarını takmadan önce bütün servoları 90°'ye getir, kolu dik duruşta monte et ve
   kendi kolunun ölçülerini `robot_arm/Config.h` içindeki `L1`–`L4` değerlerine yaz.
2. `robot_arm/robot_arm.ino` dosyasını yükle, Seri Monitör'ü 115200 baud ve "Yeni satır" ayarıyla aç, `help` yaz.

| Komut | Örnek | Anlamı |
|---|---|---|
| `go x y z [eğim]` | `go 150 0 80` | Ucu oraya götür (mm). Eğim varsayılan −90° (aşağı), `0` yatay |
| `joints a b c d` | `joints 90 60 110 90` | Servo açılarını doğrudan ver |
| `grip open / close / açı` | `grip close` | Kıskaç |
| `speed` | `speed 0.5` | Hız çarpanı (0.05–3) |
| `save [bekleme]` | `save 10` | O anki pozu kaydet, oynatırken 1 sn beklesin |
| `list` / `clear` | | Kayıtlı pozları göster / sil |
| `play [tekrar]` | `play 3` | Pozları 3 kez oynat (boş = sonsuz) |
| `stop` / `home` | | Durdur / dik duruşa dön |
| `where` | | Servo açıları ve hesaplanan uç noktası |
| `mode pot` / `mode serial` | | Potansiyometre modu / seri mod |

POT modundaki butonlar: SAVE (kısa: pozu kaydet, uzun: hepsini sil), PLAY, GRIPPER ve MODE.

Bilgisayar araçları:

```bash
pip install matplotlib pyserial
cd tools
python plot_arm.py 150 0 80               # bu nokta için kolu çiz ve servo açılarını yaz
python plot_arm.py --reach                # erişim alanı haritası
python arm_control.py --dry-run pick-place  # görevin komutlarını göndermeden yaz
python arm_control.py COM5 pick-place       # görevi çalıştır
```

`arm_control.py`, bir şey göndermeden önce görevdeki her noktanın erişilebilir olduğunu kontrol ediyor.

## Zorlandığım kısımlar

- **Ters kinematik.** Kafamda oturmasını sağlayan şey problemi ikiye ayırmak oldu: üstten bakış (taban açısı
  sadece `atan2(y, x)`) ve yandan bakış. Yandan bakınca omuz, dirsek ve bilek kosinüs teoremiyle çözülebilen bir
  üçgen oluşturuyor. Bütün çıkarım [docs/kinematics-explained.md](docs/kinematics-explained.md) dosyasında.
- **Bir noktaya iki cevap.** Çoğu noktaya dirsek yukarıdayken de aşağıdayken de ulaşılabiliyor. Kod, kol masayı
  süpürmesin diye hep dirseği yukarıda tutan çözümü seçiyor.
- **Eklemlerin birlikte varması.** Her servo aynı hızla dönse küçük eklemler erken biter ve hareket kesik kesik
  görünürdü. Hareket süresi en çok dönecek eklemden hesaplanıyor, diğerleri ona göre ölçekleniyor.

## Testler

2000 rastgele noktada gidiş-dönüş kontrolü dahil (önce ters, sonra ileri kinematik, 0.05 mm hassasiyetle) 12 test
var. Bütün sketch ayrıca sahte bir Arduino kütüphanesiyle derlenip çalıştırılıyor:

```bash
cd test && ./run_tests.sh
```

Şimdiye kadar bu şekilde test edildi, kurulmuş bir kolda henüz denenmedi; gerçek donanımda kol ölçüleri ve servo
yönlerinin ayarlanması gerekecek.

## Sırada ne var?

Sadece kare görevinde değil her `go` komutunda düz çizgide hareket, kaydırıcılı küçük bir arayüz ve masadaki
cisimleri bulmak için bir kamera denemek.

---
*Bu bir öğrenme projesi. Claude adlı yapay zekâ asistanıyla birlikte yazdım ve her parçanın nasıl çalıştığını
öğrenmek için kullanıyorum.*
