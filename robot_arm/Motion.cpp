#include "Motion.h"
#include "Kinematics.h"

static const uint8_t ALL_PINS[5] = { SERVO_PIN[0], SERVO_PIN[1], SERVO_PIN[2], SERVO_PIN[3], PIN_GRIPPER };

void Motion::begin(const float start[5])
{
  for (uint8_t i = 0; i < 5; i++) {
    _current[i] = _target[i] = _start[i] = start[i];
    _servo[i].attach(ALL_PINS[i]);
  }
  write();
}

void Motion::write()
{
  for (uint8_t i = 0; i < 5; i++) _servo[i].write((int)(_current[i] + 0.5f));
}

void Motion::moveTo(const float target[5], float speedFactor)
{
  float largest = 0;
  for (uint8_t i = 0; i < 5; i++) {
    _start[i] = _current[i];
    _target[i] = target[i];
    float diff = fabs(_target[i] - _start[i]);
    if (diff > largest) largest = diff;
  }
  // Duration based on the joint that moves furthest: they all arrive together
  float speed = MAX_SPEED_DEG_S * (speedFactor > 0.05f ? speedFactor : 0.05f);
  // smoothstep's peak speed is 1.5x its average -> stretch the duration to match
  _duration = (unsigned long)(largest / speed * 1500.0f);
  if (_duration < 50) _duration = 50;
  _startTime = millis();
  _moving = true;
}

bool Motion::update()
{
  if (!_moving) return false;
  unsigned long now = millis();
  if (now - _lastUpdate < UPDATE_MS) return true;
  _lastUpdate = now;

  float t = (float)(now - _startTime) / (float)_duration;
  float s = smoothStep(t);
  for (uint8_t i = 0; i < 5; i++)
    _current[i] = _start[i] + (_target[i] - _start[i]) * s;
  write();
  if (t >= 1.0f) _moving = false;
  return _moving;
}

void Motion::jumpTo(const float target[5])
{
  for (uint8_t i = 0; i < 5; i++) _current[i] = _target[i] = target[i];
  _moving = false;
  write();
}
