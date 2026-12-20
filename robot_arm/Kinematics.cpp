#include "Kinematics.h"
#include <math.h>

float degToRad(float d) { return d * 0.017453292519943295f; }
float radToDeg(float r) { return r * 57.29577951308232f; }

Point forwardKinematics(const Joints& q, const ArmLengths& k)
{
  float a1 = q.shoulder;
  float a2 = q.shoulder + q.elbow;
  float a3 = q.shoulder + q.elbow + q.wrist;
  float r = k.L2 * cosf(a1) + k.L3 * cosf(a2) + k.L4 * cosf(a3);   // horizontal reach
  float z = k.L1 + k.L2 * sinf(a1) + k.L3 * sinf(a2) + k.L4 * sinf(a3);
  return { r * cosf(q.base), r * sinf(q.base), z };
}

bool inverseKinematics(const Point& p, float pitch, const ArmLengths& k, Joints& q, bool elbowUp)
{
  // 1) Base angle: direction of the point seen from above
  q.base = atan2f(p.y, p.x);
  float r = sqrtf(p.x * p.x + p.y * p.y);
  float z = p.z - k.L1;

  // 2) Wrist point: step back from the tip by the gripper length
  float rw = r - k.L4 * cosf(pitch);
  float zw = z - k.L4 * sinf(pitch);

  // 3) Shoulder-elbow-wrist triangle: law of cosines
  float D = (rw * rw + zw * zw - k.L2 * k.L2 - k.L3 * k.L3) / (2.0f * k.L2 * k.L3);
  if (D > 1.0f || D < -1.0f) return false;                 // Too far or too close
  float s = sqrtf(1.0f - D * D);
  q.elbow = atan2f(elbowUp ? -s : s, D);

  // 4) Shoulder angle
  q.shoulder = atan2f(zw, rw) - atan2f(k.L3 * sinf(q.elbow), k.L2 + k.L3 * cosf(q.elbow));

  // 5) Wrist: the total angle must equal the gripper pitch
  q.wrist = pitch - q.shoulder - q.elbow;
  return true;
}

float smoothStep(float t)
{
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  return t * t * (3.0f - 2.0f * t);        // smoothstep: zero speed at both ends
}
