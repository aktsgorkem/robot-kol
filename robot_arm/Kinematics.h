// =============================================================================
//  Kinematics.h – Forward and inverse kinematics (no hardware, tested on a PC)
//  Coordinates in mm, angles in radians. Origin: centre of the base on the floor.
// =============================================================================
#pragma once

struct Point { float x, y, z; };
struct Joints { float base, shoulder, elbow, wrist; };   // radians

struct ArmLengths { float L1, L2, L3, L4; };

// Gripper tip position from joint angles
Point forwardKinematics(const Joints& q, const ArmLengths& k);

// Joint angles for a tip position (x,y,z) and gripper pitch (radians, 0 = horizontal, -90° = pointing down).
// Returns false if the point is out of reach. elbowUp=true: elbow stays up (doesn't hit the table).
bool inverseKinematics(const Point& p, float pitch, const ArmLengths& k, Joints& q, bool elbowUp = true);

// 0..1 -> 0..1 curve for smooth moves between poses (start slow, speed up, stop slow)
float smoothStep(float t);

float degToRad(float d);
float radToDeg(float r);
