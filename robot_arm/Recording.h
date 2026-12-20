// Recorded poses: an array in RAM, a permanent copy in EEPROM
#pragma once
#include <stdint.h>

struct Pose {
  uint8_t servo[5];      // 4 joints + gripper (servo angle, degrees)
  uint8_t wait;          // Pause at this pose (x100 ms)
};

struct PoseList {
  Pose pose[30];
  uint8_t count = 0;
  bool add(const Pose& p, uint8_t capacity);
  void clear() { count = 0; }
  uint8_t checksum() const;
};
