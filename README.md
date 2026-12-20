# 4-Axis Robot Arm

*[Türkçe](README.tr.md)*

A desktop robot arm with five servos and inverse kinematics. You tell it "go to this point" in millimetres
and it works out how far each joint has to turn. You can also move it by hand with potentiometers, save poses
and have it play them back. I wrote this to finally understand the kinematics we only saw as formulas
on the board in class.

## What it does

- **Goes to a coordinate.** `go 150 0 80` moves the gripper tip to x=150, y=0, z=80 mm, pointing down.
- **Knows where it is.** Forward kinematics turns the current servo angles back into a tip position (`where`).
- **Refuses impossible moves.** If a point is out of reach or would push a servo past its limit, it doesn't
  move and says why.
- **Moves smoothly.** All joints start and arrive at the same time, starting slow and stopping slow.
- **Learns by example.** In POT mode you drive it with four potentiometers, save poses with a button and then
  loop through them. Up to 30 poses are kept in EEPROM with a checksum.
- **Can be scripted from a PC.** Python tools draw the arm's pose and reachable area and run ready-made tasks
  like pick-and-place or drawing a square.

## Parts

Arduino Uno, three MG996R servos (base, shoulder, elbow), two SG90/MG90S servos (wrist, gripper), a 4-axis arm
frame (acrylic or 3D printed, MeArm-like), four 10 kΩ pots, four buttons and a **separate 5–6 V, 3 A+ supply**.
Never power the servos from the Arduino's 5V pin: an MG996R can pull more than an amp and reset the board.
Wiring and the calibration steps are in [docs/wiring-and-calibration.md](docs/wiring-and-calibration.md).

## Running it

1. Calibrate first: set all servos to 90° before fitting the horns, assemble the arm upright, and measure your
   own link lengths into `L1`–`L4` in `robot_arm/Config.h`.
2. Upload `robot_arm/robot_arm.ino`, open the Serial Monitor at 115200 baud with "Newline" and type `help`.

| Command | Example | Meaning |
|---|---|---|
| `go x y z [pitch]` | `go 150 0 80` | Move the tip there (mm). Pitch defaults to −90° (down), `0` is horizontal |
| `joints a b c d` | `joints 90 60 110 90` | Set servo angles directly |
| `grip open / close / angle` | `grip close` | Gripper |
| `speed` | `speed 0.5` | Speed factor (0.05–3) |
| `save [wait]` | `save 10` | Save the current pose, pause 1 s on it during playback |
| `list` / `clear` | | Show / delete saved poses |
| `play [repeat]` | `play 3` | Play the poses 3 times (empty = forever) |
| `stop` / `home` | | Stop / return to the upright pose |
| `where` | | Servo angles and the calculated tip position |
| `mode pot` / `mode serial` | | Potentiometer mode / serial mode |

The buttons in POT mode: SAVE (short: save pose, long: clear all), PLAY, GRIPPER and MODE.

PC tools:

```bash
pip install matplotlib pyserial
cd tools
python plot_arm.py 150 0 80               # draw the arm for this point and print the servo angles
python plot_arm.py --reach                # map of the reachable area
python arm_control.py --dry-run pick-place  # print a task's commands without sending them
python arm_control.py COM5 pick-place       # run the task
```

`arm_control.py` checks that every point in a task is reachable before it sends anything.

## The tricky parts

- **The inverse kinematics.** The trick that made it click was splitting the problem into a top view (the base
  angle is just `atan2(y, x)`) and a side view, where the shoulder, elbow and wrist form a triangle you can
  solve with the law of cosines. The full derivation is in [docs/kinematics-explained.md](docs/kinematics-explained.md).
- **Two answers for one point.** Most points can be reached with the elbow up or down. The code always picks
  elbow up so the arm doesn't sweep through the table.
- **Making the joints arrive together.** If every servo moves at the same speed, the small joints would finish early
  and the path would look jerky. The move time comes from the joint that has the furthest to go,
  and the others are scaled to match.

## Tests

12 tests, including a round trip on 2000 random points (inverse kinematics, then forward kinematics, checked to
0.05 mm). The whole sketch is also compiled and run against a fake Arduino API:

```bash
cd test && ./run_tests.sh
```

So far it has been tested this way, not on an assembled arm, so the link lengths and servo directions will
need adjusting on real hardware.

## What's next

Straight-line moves for every `go` command instead of only in the square task, a small GUI with sliders, and
trying a camera to find objects on the table.

---
*This is a study project. I wrote it together with Claude, an AI assistant, and I'm using it to learn how
each part works.*
