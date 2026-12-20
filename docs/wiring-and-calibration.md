# Wiring and Calibration

## Pins

| Part | Arduino |
|---|---|
| Base servo | D3 |
| Shoulder servo | D5 |
| Elbow servo | D6 |
| Wrist servo | D9 |
| Gripper servo | D10 |
| Pots 1–4 (base, shoulder, elbow, wrist), middle pins | A0–A3 |
| SAVE / PLAY / GRIPPER / MODE buttons | D2 / D4 / D7 / D8 (other leg to GND) |

Servo power: the + of an external 5–6 V supply goes to the red wire of every servo, the − goes to the brown
wires **and to the Arduino GND**. Put a 1000 µF capacitor across the supply output.

## Calibration steps

1. Before fitting the horns, send `joints 90 90 90 90` (or write 90° to all of them with an empty sketch).
2. Assemble the arm in this pose:
   - **Base 90°** → the arm faces forward (x axis)
   - **Shoulder 90°** → upper arm straight up
   - **Elbow 90°** → forearm parallel to the floor, pointing forward
   - **Wrist 90°** → gripper in line with the forearm
3. Measure the links with a ruler and put them in `Config.h`:
   - `L1`: floor to the centre of the shoulder shaft
   - `L2`: shoulder shaft – elbow shaft
   - `L3`: elbow shaft – wrist shaft
   - `L4`: wrist shaft – gripper fingertip
4. If a joint turns the wrong way, set its `SERVO_DIR` to `-1`.
5. If a servo hits something mechanically, narrow its `SERVO_MIN` / `SERVO_MAX` (a stalled servo burns out).
6. Check: put a sheet of paper on the table, send `go 150 0 30` and `go 150 50 30`, mark where the tip lands and
   measure with a ruler. If it's more than 5 mm off, correct the L values.

## Why the "elbow up" solution?

The same point can be reached with two elbow positions (elbow up or elbow down).
To avoid hitting the table, the code always picks the solution that keeps the elbow up (`elbowUp = true`).
