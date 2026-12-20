// =============================================================================
//  ROBOT ARM – Config.h  (Arduino Uno + 5 servos: 4 axes + gripper)
// =============================================================================
#pragma once
#include <Arduino.h>

// ---------------- Servo pins ----------------
const uint8_t JOINT_COUNT = 4;                  // base, shoulder, elbow, wrist
const uint8_t SERVO_PIN[JOINT_COUNT] = { 3, 5, 6, 9 };
const uint8_t PIN_GRIPPER = 10;

// ---------------- Manual control (teach) ----------------
const uint8_t POT_PIN[JOINT_COUNT] = { A0, A1, A2, A3 };
const uint8_t PIN_BTN_SAVE    = 2;    // Short: save pose, long (1 s): clear saved poses
const uint8_t PIN_BTN_PLAY    = 4;    // Play / stop the recorded motion
const uint8_t PIN_BTN_GRIPPER = 7;    // Open/close the gripper
const uint8_t PIN_BTN_MODE    = 8;    // POT mode <-> SERIAL mode
const uint8_t PIN_LED = 13;

// ---------------- Link lengths (mm) – measure your own arm and update ----------------
const float L1 = 70.0f;    // Floor to shoulder axis
const float L2 = 105.0f;   // Shoulder – elbow
const float L3 = 98.0f;    // Elbow – wrist
const float L4 = 60.0f;    // Wrist – gripper tip

// ---------------- Servo mapping: servo_angle = center + dir * joint_angle ----------------
// Joint angles (degrees):
//   base     : 0 = forward (x axis), + to the left
//   shoulder : 0 = horizontal forward, 90 = straight up
//   elbow    : 0 = straight, negative = bent downward (elbow stays up)
//   wrist    : 0 = in line with the forearm
const float SERVO_CENTER[JOINT_COUNT] = { 90, 0, 180, 90 };
const int8_t SERVO_DIR[JOINT_COUNT]   = { 1, 1, 1, 1 };
const uint8_t SERVO_MIN[JOINT_COUNT]  = { 0, 10, 20, 0 };    // Mechanical limits
const uint8_t SERVO_MAX[JOINT_COUNT]  = { 180, 170, 180, 180 };
const uint8_t GRIPPER_OPEN = 40, GRIPPER_CLOSED = 110;

// ---------------- Motion ----------------
const float MAX_SPEED_DEG_S = 90.0f;     // Speed of the fastest joint
const unsigned long UPDATE_MS = 15;      // Servo update period
const uint8_t RECORD_CAPACITY = 30;      // Number of poses that fit in EEPROM
const long SERIAL_BAUD = 115200;
