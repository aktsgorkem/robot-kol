// Kinematics and recording tests. Run with: ./run_tests.sh
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include "Kinematics.h"
#include "Recording.h"

int failures = 0;
#define CHECK(x, m) do { if(!(x)) { printf("FAIL: %s\n", m); failures++; } else printf("  ok: %s\n", m); } while(0)
const ArmLengths K = { 70, 105, 98, 60 };

float distance(Point a, Point b) { return sqrtf((a.x-b.x)*(a.x-b.x) + (a.y-b.y)*(a.y-b.y) + (a.z-b.z)*(a.z-b.z)); }

int main()
{
  printf("Forward kinematics\n");
  Joints flat = { 0, 0, 0, 0 };
  Point p = forwardKinematics(flat, K);
  CHECK(fabsf(p.x - 263) < 0.01f && fabsf(p.z - 70) < 0.01f, "Arm stretched out flat: x = L2+L3+L4 = 263, z = L1");
  Joints up = { 0, degToRad(90), 0, 0 };
  p = forwardKinematics(up, K);
  CHECK(fabsf(p.x) < 0.01f && fabsf(p.z - 333) < 0.01f, "Arm straight up: z = 70+263 = 333");
  Joints left = { degToRad(90), 0, 0, 0 };
  p = forwardKinematics(left, K);
  CHECK(fabsf(p.y - 263) < 0.01f && fabsf(p.x) < 0.01f, "Base at 90 degrees: arm along the y axis");

  printf("Inverse kinematics -> forward kinematics (round trip)\n");
  int good = 0, tried = 0;
  srand(42);
  for (int i = 0; i < 2000; i++) {
    Point target = { (float)(rand() % 300 - 150), (float)(rand() % 300 - 150), (float)(rand() % 250) };
    float pitch = degToRad((float)(rand() % 180 - 90));
    Joints q;
    if (!inverseKinematics(target, pitch, K, q)) continue;
    tried++;
    Point found = forwardKinematics(q, K);
    float totalPitch = q.shoulder + q.elbow + q.wrist;
    if (distance(target, found) < 0.05f && fabsf(totalPitch - pitch) < 1e-3f) good++;
  }
  printf("  %d of %d reachable points verified to within 0.05 mm\n", good, tried);
  CHECK(tried > 300 && good == tried, "Every reachable point is correct");

  Joints q;
  CHECK(!inverseKinematics({ 400, 0, 70 }, 0, K, q), "A point that's too far is rejected");
  CHECK(inverseKinematics({ 150, 0, 80 }, degToRad(-90), K, q), "150,0,80 is reachable pointing down");
  CHECK(q.elbow < 0, "Elbow-up solution (negative elbow angle)");
  float s1 = radToDeg(q.shoulder), s2 = 180 + radToDeg(q.elbow), s3 = 90 + radToDeg(q.wrist);
  printf("  servos: shoulder=%.1f elbow=%.1f wrist=%.1f\n", s1, s2, s3);
  CHECK(s1 >= 10 && s1 <= 170 && s2 >= 20 && s2 <= 180 && s3 >= 0 && s3 <= 180,
        "Servo angles for the example command are within the mechanical limits");

  printf("Smooth step\n");
  CHECK(smoothStep(0) == 0 && smoothStep(1) == 1 && fabsf(smoothStep(0.5f) - 0.5f) < 1e-6f, "Points 0, 0.5, 1");
  CHECK(smoothStep(0.1f) < 0.1f && smoothStep(0.9f) > 0.9f, "Slow at the start and the end");

  printf("Pose list\n");
  PoseList k;
  Pose p1 = { { 90, 90, 90, 90, 40 }, 5 };
  for (int i = 0; i < 3; i++) k.add(p1, 3);
  CHECK(k.count == 3 && !k.add(p1, 3), "Doesn't add past capacity");
  uint8_t c1 = k.checksum();
  k.pose[1].servo[2] = 91;
  CHECK(k.checksum() != c1, "Changing one byte changes the checksum");

  printf(failures ? "\n%d TEST(S) FAILED\n" : "\nALL TESTS PASSED\n", failures);
  return failures != 0;
}
