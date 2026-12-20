# Kinematics – Deriving the Formulas

The arm has 4 joints: base (around the z axis), shoulder, elbow and wrist (all three around a horizontal axis).
Since the shoulder, elbow and wrist work in the same vertical plane, the problem splits into a
**top view + side view**.

## Forward kinematics (angles to position)

In the side view each link turns by its own angle added to the one before it:

```
a1 = θ_shoulder
a2 = θ_shoulder + θ_elbow
a3 = θ_shoulder + θ_elbow + θ_wrist          (angle of the gripper relative to the floor)

r = L2·cos(a1) + L3·cos(a2) + L4·cos(a3)     (horizontal distance)
z = L1 + L2·sin(a1) + L3·sin(a2) + L4·sin(a3)
```

In the top view, the distance r is rotated by the base angle:

```
x = r·cos(θ_base)
y = r·sin(θ_base)
```

## Inverse kinematics (position to angles)

**1. Base:** `θ_base = atan2(y, x)`, `r = √(x² + y²)`

**2. Wrist point:** since the gripper pitch (φ) is known, step back L4 from the tip:
```
r_w = r − L4·cos(φ)
z_w = (z − L1) − L4·sin(φ)
```

**3. Elbow (law of cosines):** the shoulder, elbow and wrist form a triangle with sides L2, L3 and the
shoulder-to-wrist distance d = √(r_w² + z_w²):
```
d² = L2² + L3² + 2·L2·L3·cos(θ_elbow)
cos(θ_elbow) = D = (r_w² + z_w² − L2² − L3²) / (2·L2·L3)
```
If |D| > 1 the point is either too far or too close: **unreachable**.
```
θ_elbow = atan2(−√(1 − D²), D)      (minus sign: elbow up)
```

**4. Shoulder:**
```
θ_shoulder = atan2(z_w, r_w) − atan2(L3·sin(θ_elbow), L2 + L3·cos(θ_elbow))
```
The first term is the angle of the line from the shoulder to the wrist, the second is the triangle's inner
angle at the shoulder.

**5. Wrist:** the total angle has to be φ:
```
θ_wrist = φ − θ_shoulder − θ_elbow
```

## Verification

`test/test_kinematics.cpp` generates 2000 random points, finds the angles with inverse kinematics, calculates
the point back with forward kinematics and checks that the two are within 0.05 mm of each other.

## Why atan2 and not atan?

`atan(y/x)` only returns −90° … +90° and is undefined at x = 0. `atan2(y, x)` tells all four quadrants apart
(for example it correctly gives 180° when the arm faces backwards). Robotics angle calculations always use atan2.
