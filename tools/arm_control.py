"""Controls the robot arm from a PC and runs ready-made tasks.

Requires: pip install pyserial
Usage:
  python arm_control.py COM5                   # interactive: type commands (Windows)
  python arm_control.py /dev/ttyUSB0 pick-place
  python arm_control.py COM5 square            # draws a square in the air
  python arm_control.py COM5 --dry-run square  # prints the commands without connecting to the arm
"""
import sys
import time

from kinematics import inverse, servo_angles


def task_pick_place():
    """Picks up a small object at point A and drops it at point B."""
    A, B, HIGH = (150, -70), (150, 70), 90
    return [
        "speed 0.8", "grip open",
        f"go {A[0]} {A[1]} {HIGH}", f"go {A[0]} {A[1]} 40", "grip close", "wait 0.5",
        f"go {A[0]} {A[1]} {HIGH}",
        f"go {B[0]} {B[1]} {HIGH}", f"go {B[0]} {B[1]} 45", "grip open", "wait 0.5",
        f"go {B[0]} {B[1]} {HIGH}", "home",
    ]


def task_square(center=(140, 0), z=60, side=60, steps=10):
    """Draws a square in the air (tape a pen to the gripper to see how straight the lines are)."""
    cx, cy = center
    h = side / 2
    corners = [(cx - h, cy - h), (cx + h, cy - h), (cx + h, cy + h), (cx - h, cy + h), (cx - h, cy - h)]
    commands = ["speed 1.5"]
    for (x0, y0), (x1, y1) in zip(corners, corners[1:]):
        for i in range(steps):                     # Split each side into small steps: straight line
            t = i / steps
            commands.append(f"go {x0 + (x1 - x0) * t:.1f} {y0 + (y1 - y0) * t:.1f} {z}")
    commands.append(f"go {corners[-1][0]} {corners[-1][1]} {z}")
    return commands


TASKS = {"pick-place": task_pick_place, "square": task_square}


def check(commands):
    """Before sending, checks that every 'go' command is reachable."""
    problems = []
    for c in commands:
        if c.startswith("go "):
            v = [float(s) for s in c.split()[1:]]
            q = inverse(v[0], v[1], v[2], v[3] if len(v) > 3 else -90)
            if q is None or not servo_angles(q)[1]:
                problems.append(c)
    return problems


def send(port, commands):
    import serial                                   # pyserial
    with serial.Serial(port, 115200, timeout=0.1) as s:
        time.sleep(2)                               # The Arduino resets when the port opens
        s.reset_input_buffer()
        for c in commands:
            if c.startswith("wait "):
                time.sleep(float(c.split()[1])); continue
            s.write((c + "\n").encode())
            print(">", c)
            time.sleep(0.05)
            while s.in_waiting:
                print("  ", s.readline().decode(errors="ignore").strip())
            if c.startswith(("go", "home", "grip", "joints")):
                time.sleep(0.6 if c.startswith("go") else 1.0)   # wait for the move to finish


def interactive(port):
    import serial
    with serial.Serial(port, 115200, timeout=0.1) as s:
        time.sleep(2)
        print("Connected. Type commands ('quit' to exit, 'help' for the command list).")
        while True:
            while s.in_waiting:
                print("  ", s.readline().decode(errors="ignore").strip())
            c = input("> ").strip()
            if c == "quit":
                break
            s.write((c + "\n").encode())
            time.sleep(0.2)


def main(a):
    if not a:
        print(__doc__); return 1
    dry = "--dry-run" in a
    a = [x for x in a if x != "--dry-run"]
    if len(a) == 1 and not dry:
        interactive(a[0]); return 0
    task = a[-1]
    if task not in TASKS:
        print("Tasks:", ", ".join(TASKS)); return 1
    commands = TASKS[task]()
    problems = check(commands)
    if problems:
        print("Some points are out of reach, nothing was sent:", *problems, sep="\n  "); return 1
    if dry:
        print("\n".join(commands)); return 0
    send(a[0], commands)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
