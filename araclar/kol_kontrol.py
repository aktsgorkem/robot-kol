"""Robot kolu bilgisayardan kontrol eder ve hazır görevleri çalıştırır.

Gerekli: pip install pyserial
Kullanım:
  python kol_kontrol.py COM5               # etkileşimli: komutları yaz (Windows)
  python kol_kontrol.py /dev/ttyUSB0 al-birak
  python kol_kontrol.py COM5 kare          # havada kare çizer
  python kol_kontrol.py COM5 --dene kare   # kola bağlanmadan komutları ekrana yazar
"""
import sys
import time

from kinematik import ters, servo_acilari


def gorev_al_birak():
    """A noktasındaki küçük cismi alıp B noktasına bırakır."""
    A, B, YUKSEK = (150, -70), (150, 70), 90
    return [
        "hiz 0.8", "kiskac ac",
        f"git {A[0]} {A[1]} {YUKSEK}", f"git {A[0]} {A[1]} 40", "kiskac kapa", "bekle 0.5",
        f"git {A[0]} {A[1]} {YUKSEK}",
        f"git {B[0]} {B[1]} {YUKSEK}", f"git {B[0]} {B[1]} 45", "kiskac ac", "bekle 0.5",
        f"git {B[0]} {B[1]} {YUKSEK}", "ev",
    ]


def gorev_kare(merkez=(140, 0), z=60, kenar=60, adim=10):
    """Havada kare çizer (çizgi hassasiyetini görmek için kalem takabilirsin)."""
    cx, cy = merkez
    h = kenar / 2
    koseler = [(cx - h, cy - h), (cx + h, cy - h), (cx + h, cy + h), (cx - h, cy + h), (cx - h, cy - h)]
    komutlar = ["hiz 1.5"]
    for (x0, y0), (x1, y1) in zip(koseler, koseler[1:]):
        for i in range(adim):                      # Kenarı küçük adımlara böl: düz çizgi
            t = i / adim
            komutlar.append(f"git {x0 + (x1 - x0) * t:.1f} {y0 + (y1 - y0) * t:.1f} {z}")
    komutlar.append(f"git {koseler[-1][0]} {koseler[-1][1]} {z}")
    return komutlar


GOREVLER = {"al-birak": gorev_al_birak, "kare": gorev_kare}


def kontrol_et(komutlar):
    """Göndermeden önce her 'git' komutunun erişilebilir olduğunu kontrol eder."""
    sorun = []
    for k in komutlar:
        if k.startswith("git "):
            v = [float(s) for s in k.split()[1:]]
            q = ters(v[0], v[1], v[2], v[3] if len(v) > 3 else -90)
            if q is None or not servo_acilari(q)[1]:
                sorun.append(k)
    return sorun


def gonder(port, komutlar):
    import serial                                   # pyserial
    with serial.Serial(port, 115200, timeout=0.1) as s:
        time.sleep(2)                               # Arduino açılışta resetlenir
        s.reset_input_buffer()
        for k in komutlar:
            if k.startswith("bekle "):
                time.sleep(float(k.split()[1])); continue
            s.write((k + "\n").encode())
            print(">", k)
            time.sleep(0.05)
            while s.in_waiting:
                print("  ", s.readline().decode(errors="ignore").strip())
            if k.startswith(("git", "ev", "kiskac", "eklem")):
                time.sleep(0.6 if k.startswith("git") else 1.0)   # hareketin bitmesini bekle


def etkilesimli(port):
    import serial
    with serial.Serial(port, 115200, timeout=0.1) as s:
        time.sleep(2)
        print("Bağlandı. Komut yaz ('cik' ile çık, 'yardim' ile komut listesi).")
        while True:
            while s.in_waiting:
                print("  ", s.readline().decode(errors="ignore").strip())
            k = input("> ").strip()
            if k == "cik":
                break
            s.write((k + "\n").encode())
            time.sleep(0.2)


def main(a):
    if not a:
        print(__doc__); return 1
    dene = "--dene" in a
    a = [x for x in a if x != "--dene"]
    if len(a) == 1 and not dene:
        etkilesimli(a[0]); return 0
    gorev = a[-1]
    if gorev not in GOREVLER:
        print("Görevler:", ", ".join(GOREVLER)); return 1
    komutlar = GOREVLER[gorev]()
    sorun = kontrol_et(komutlar)
    if sorun:
        print("Erişilemeyen noktalar var, gönderilmedi:", *sorun, sep="\n  "); return 1
    if dene:
        print("\n".join(komutlar)); return 0
    gonder(a[0], komutlar)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
