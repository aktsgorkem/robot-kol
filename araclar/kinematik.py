"""robot_kol/Kinematik.cpp'nin Python karşılığı (aynı formüller)."""
from math import atan2, cos, sin, sqrt, radians, degrees

L1, L2, L3, L4 = 70.0, 105.0, 98.0, 60.0
SERVO_MERKEZ = (90, 0, 180, 90)
SERVO_MIN = (0, 10, 20, 0)
SERVO_MAX = (180, 170, 180, 180)


def ileri(taban, omuz, dirsek, bilek):
    """Eklem açıları (radyan) -> eklem noktaları listesi [(x,y,z), ...] (taban, omuz, dirsek, bilek, uç)."""
    a1, a2, a3 = omuz, omuz + dirsek, omuz + dirsek + bilek
    r = [0.0, 0.0, L2 * cos(a1)]
    r.append(r[-1] + L3 * cos(a2))
    r.append(r[-1] + L4 * cos(a3))
    z = [0.0, L1, L1 + L2 * sin(a1)]
    z.append(z[-1] + L3 * sin(a2))
    z.append(z[-1] + L4 * sin(a3))
    return [(ri * cos(taban), ri * sin(taban), zi) for ri, zi in zip(r, z)]


def ters(x, y, z, egim_derece=-90.0, dirsek_yukari=True):
    """Uç noktası -> eklem açıları (radyan) ya da None (erişilemez)."""
    egim = radians(egim_derece)
    taban = atan2(y, x)
    r = sqrt(x * x + y * y)
    zz = z - L1
    rw, zw = r - L4 * cos(egim), zz - L4 * sin(egim)
    D = (rw * rw + zw * zw - L2 * L2 - L3 * L3) / (2 * L2 * L3)
    if abs(D) > 1:
        return None
    s = sqrt(1 - D * D)
    dirsek = atan2(-s if dirsek_yukari else s, D)
    omuz = atan2(zw, rw) - atan2(L3 * sin(dirsek), L2 + L3 * cos(dirsek))
    bilek = egim - omuz - dirsek
    return taban, omuz, dirsek, bilek


def servo_acilari(eklemler):
    """Eklem açıları (radyan) -> servo açıları (derece) ve sınır içinde mi."""
    s = [SERVO_MERKEZ[i] + degrees(a) for i, a in enumerate(eklemler)]
    tamam = all(SERVO_MIN[i] <= s[i] <= SERVO_MAX[i] for i in range(4))
    return s, tamam
