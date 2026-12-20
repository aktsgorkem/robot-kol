"""Robot kolun duruşunu ve erişim alanını çizer.

Kullanım:
  python kol_ciz.py 150 0 80            # bu noktaya giden kol duruşu (kıskaç aşağı bakar)
  python kol_ciz.py 150 0 80 0          # kıskaç yatay
  python kol_ciz.py --alan              # yandan bakışta erişim alanı (servo sınırları dahil)
"""
import sys
from math import radians
import matplotlib.pyplot as plt
from kinematik import ters, ileri, servo_acilari


def kol_ciz(x, y, z, egim):
    q = ters(x, y, z, egim)
    if q is None:
        print("Bu nokta erişim alanı dışında.")
        return
    servo, tamam = servo_acilari(q)
    print("Servo açıları:", " ".join(f"{s:.1f}" for s in servo), "" if tamam else "  <-- SINIR DISI!")
    print(f"Seri komut:  git {x:g} {y:g} {z:g} {egim:g}")
    noktalar = ileri(*q)
    fig = plt.figure(figsize=(9, 4.5))
    ax = fig.add_subplot(1, 2, 1, projection="3d")
    xs, ys, zs = zip(*noktalar)
    ax.plot(xs, ys, zs, "-o", lw=4, color="tab:blue")
    ax.scatter([x], [y], [z], color="red", s=60)
    ax.set_xlim(-250, 250); ax.set_ylim(-250, 250); ax.set_zlim(0, 350)
    ax.set_xlabel("x"); ax.set_ylabel("y"); ax.set_zlabel("z"); ax.set_title("3B")
    ax2 = fig.add_subplot(1, 2, 2)
    r = [(px ** 2 + py ** 2) ** 0.5 for px, py, _ in noktalar]
    ax2.plot(r, zs, "-o", lw=4); ax2.axhline(0, color="k")
    ax2.set_aspect("equal"); ax2.grid(True); ax2.set_title("Yandan (r-z)")
    plt.tight_layout(); plt.show()


def alan_ciz(egim=-90):
    rs, zs, renk = [], [], []
    for r in range(0, 300, 4):
        for z in range(-50, 350, 4):
            q = ters(r, 0, z, egim)
            if q is None:
                continue
            _, tamam = servo_acilari(q)
            rs.append(r); zs.append(z); renk.append("tab:green" if tamam else "tab:orange")
    plt.scatter(rs, zs, c=renk, s=6)
    plt.axhline(0, color="k")
    plt.title(f"Erişim alanı (kıskaç eğimi {egim}°)\nyeşil: erişilir, turuncu: geometrik olarak var ama servo sınırı dışında")
    plt.xlabel("Yatay uzaklık r (mm)"); plt.ylabel("Yükseklik z (mm)")
    plt.gca().set_aspect("equal"); plt.grid(True); plt.show()


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        print(__doc__)
    elif a[0] == "--alan":
        alan_ciz(float(a[1]) if len(a) > 1 else -90)
    else:
        x, y, z = map(float, a[:3])
        kol_ciz(x, y, z, float(a[3]) if len(a) > 3 else -90)
