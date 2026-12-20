// =============================================================================
//  Motion.h – Moves all servos smoothly so they start and finish together
//  (non-blocking, update() is called every loop).
// =============================================================================
#pragma once
#include <Arduino.h>
#include <Servo.h>
#include "Config.h"

class Motion {
public:
  void begin(const float start[5]);
  void moveTo(const float target[5], float speedFactor = 1.0f);  // target: servo angles
  bool update();                       // true: still moving
  bool done() const { return !_moving; }
  float angle(uint8_t i) const { return _current[i]; }
  void jumpTo(const float target[5]);  // No smoothing (pot mode)

private:
  Servo _servo[5];
  float _start[5], _target[5], _current[5];
  unsigned long _startTime = 0, _duration = 0, _lastUpdate = 0;
  bool _moving = false;
  void write();
};
