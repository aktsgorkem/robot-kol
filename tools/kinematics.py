"""Python version of robot_arm/Kinematics.cpp (same formulas)."""
from math import atan2, cos, sin, sqrt, radians, degrees

L1, L2, L3, L4 = 70.0, 105.0, 98.0, 60.0
SERVO_CENTER = (90, 0, 180, 90)
SERVO_MIN = (0, 10, 20, 0)
SERVO_MAX = (180, 170, 180, 180)


def forward(base, shoulder, elbow, wrist):
    """Joint angles (radians) -> list of joint points [(x,y,z), ...] (base, shoulder, elbow, wrist, tip)."""
    a1, a2, a3 = shoulder, shoulder + elbow, shoulder + elbow + wrist
    r = [0.0, 0.0, L2 * cos(a1)]
    r.append(r[-1] + L3 * cos(a2))
    r.append(r[-1] + L4 * cos(a3))
    z = [0.0, L1, L1 + L2 * sin(a1)]
    z.append(z[-1] + L3 * sin(a2))
    z.append(z[-1] + L4 * sin(a3))
    return [(ri * cos(base), ri * sin(base), zi) for ri, zi in zip(r, z)]


def inverse(x, y, z, pitch_deg=-90.0, elbow_up=True):
    """Tip position -> joint angles (radians), or None if out of reach."""
    pitch = radians(pitch_deg)
    base = atan2(y, x)
    r = sqrt(x * x + y * y)
    zz = z - L1
    rw, zw = r - L4 * cos(pitch), zz - L4 * sin(pitch)
    D = (rw * rw + zw * zw - L2 * L2 - L3 * L3) / (2 * L2 * L3)
    if abs(D) > 1:
        return None
    s = sqrt(1 - D * D)
    elbow = atan2(-s if elbow_up else s, D)
    shoulder = atan2(zw, rw) - atan2(L3 * sin(elbow), L2 + L3 * cos(elbow))
    wrist = pitch - shoulder - elbow
    return base, shoulder, elbow, wrist


def servo_angles(joints):
    """Joint angles (radians) -> servo angles (degrees) and whether they're within limits."""
    s = [SERVO_CENTER[i] + degrees(a) for i, a in enumerate(joints)]
    ok = all(SERVO_MIN[i] <= s[i] <= SERVO_MAX[i] for i in range(4))
    return s, ok
