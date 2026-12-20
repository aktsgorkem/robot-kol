"""Draws the robot arm's pose and its reachable area.

Usage:
  python plot_arm.py 150 0 80            # arm pose for this point (gripper pointing down)
  python plot_arm.py 150 0 80 0          # gripper horizontal
  python plot_arm.py --reach             # side view of the reachable area (servo limits included)
"""
import sys
import matplotlib.pyplot as plt
from kinematics import inverse, forward, servo_angles


def plot_arm(x, y, z, pitch):
    q = inverse(x, y, z, pitch)
    if q is None:
        print("This point is outside the reachable area.")
        return
    servo, ok = servo_angles(q)
    print("Servo angles:", " ".join(f"{s:.1f}" for s in servo), "" if ok else "  <-- OUT OF LIMITS!")
    print(f"Serial command:  go {x:g} {y:g} {z:g} {pitch:g}")
    points = forward(*q)
    fig = plt.figure(figsize=(9, 4.5))
    ax = fig.add_subplot(1, 2, 1, projection="3d")
    xs, ys, zs = zip(*points)
    ax.plot(xs, ys, zs, "-o", lw=4, color="tab:blue")
    ax.scatter([x], [y], [z], color="red", s=60)
    ax.set_xlim(-250, 250); ax.set_ylim(-250, 250); ax.set_zlim(0, 350)
    ax.set_xlabel("x"); ax.set_ylabel("y"); ax.set_zlabel("z"); ax.set_title("3D")
    ax2 = fig.add_subplot(1, 2, 2)
    r = [(px ** 2 + py ** 2) ** 0.5 for px, py, _ in points]
    ax2.plot(r, zs, "-o", lw=4); ax2.axhline(0, color="k")
    ax2.set_aspect("equal"); ax2.grid(True); ax2.set_title("Side view (r-z)")
    plt.tight_layout(); plt.show()


def plot_reach(pitch=-90):
    rs, zs, colors = [], [], []
    for r in range(0, 300, 4):
        for z in range(-50, 350, 4):
            q = inverse(r, 0, z, pitch)
            if q is None:
                continue
            _, ok = servo_angles(q)
            rs.append(r); zs.append(z); colors.append("tab:green" if ok else "tab:orange")
    plt.scatter(rs, zs, c=colors, s=6)
    plt.axhline(0, color="k")
    plt.title(f"Reachable area (gripper pitch {pitch}°)\ngreen: reachable, orange: geometrically possible but outside servo limits")
    plt.xlabel("Horizontal distance r (mm)"); plt.ylabel("Height z (mm)")
    plt.gca().set_aspect("equal"); plt.grid(True); plt.show()


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        print(__doc__)
    elif a[0] == "--reach":
        plot_reach(float(a[1]) if len(a) > 1 else -90)
    else:
        x, y, z = map(float, a[:3])
        plot_arm(x, y, z, float(a[3]) if len(a) > 3 else -90)
