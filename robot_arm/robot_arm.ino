// =============================================================================
//  4-AXIS ROBOT ARM – Arduino Uno
//    * POT mode    : drive by hand with 4 potentiometers, save poses with a button (teach)
//    * SERIAL mode : coordinate commands from a PC like "go 150 0 80" (inverse kinematics)
//    * PLAY        : replays the saved poses in order, with smooth moves between them
//  Poses are kept in EEPROM, so they survive a power cut.
// =============================================================================
#include <EEPROM.h>
#include "Config.h"
#include "Kinematics.h"
#include "Motion.h"
#include "Recording.h"

const ArmLengths ARM = { L1, L2, L3, L4 };
const float HOME_POSE[5] = { 90, 90, 90, 90, GRIPPER_OPEN };   // Standing straight up

enum Mode { MODE_POT, MODE_SERIAL, MODE_PLAY };
const char* MODE_NAME[] = { "POT", "SERIAL", "PLAY" };
Mode mode = MODE_SERIAL;

Motion motion;
PoseList poses;
float gripper = GRIPPER_OPEN;
float speedFactor = 1.0f;

// Playback
uint8_t playIndex = 0;
int playRepeat = 0;            // 0 = forever
int playRound = 0;
bool waiting = false;
unsigned long waitEnd = 0;

// Buttons
struct Button { uint8_t pin; bool prev; unsigned long pressedAt; bool longPress; };
Button btnSave    = { PIN_BTN_SAVE,    HIGH, 0, false };
Button btnPlay    = { PIN_BTN_PLAY,    HIGH, 0, false };
Button btnGripper = { PIN_BTN_GRIPPER, HIGH, 0, false };
Button btnMode    = { PIN_BTN_MODE,    HIGH, 0, false };

char line[40];
uint8_t lineLength = 0;

// -----------------------------------------------------------------------------
//  Joint angle (degrees) <-> servo angle
// -----------------------------------------------------------------------------
float jointToServo(uint8_t i, float jointDeg) { return SERVO_CENTER[i] + SERVO_DIR[i] * jointDeg; }
float servoToJoint(uint8_t i, float servoDeg) { return (servoDeg - SERVO_CENTER[i]) * SERVO_DIR[i]; }

bool servosInLimits(const float s[JOINT_COUNT])
{
  for (uint8_t i = 0; i < JOINT_COUNT; i++)
    if (s[i] < SERVO_MIN[i] || s[i] > SERVO_MAX[i]) return false;
  return true;
}

Point currentPosition()
{
  Joints q = {
    degToRad(servoToJoint(0, motion.angle(0))), degToRad(servoToJoint(1, motion.angle(1))),
    degToRad(servoToJoint(2, motion.angle(2))), degToRad(servoToJoint(3, motion.angle(3))) };
  return forwardKinematics(q, ARM);
}

// -----------------------------------------------------------------------------
//  EEPROM: [0]=signature 0xA7, [1]=count, [2]=checksum, [3..]=poses
// -----------------------------------------------------------------------------
void savePoses()
{
  EEPROM.update(0, 0xA7);
  EEPROM.update(1, poses.count);
  EEPROM.update(2, poses.checksum());
  for (uint8_t i = 0; i < poses.count; i++) EEPROM.put(3 + i * sizeof(Pose), poses.pose[i]);
}

void loadPoses()
{
  if (EEPROM.read(0) != 0xA7) return;
  uint8_t count = EEPROM.read(1);
  if (count > RECORD_CAPACITY) return;
  poses.count = count;
  for (uint8_t i = 0; i < count; i++) EEPROM.get(3 + i * sizeof(Pose), poses.pose[i]);
  if (EEPROM.read(2) != poses.checksum()) { poses.clear(); Serial.println(F("Saved poses corrupt, cleared")); }
}

// -----------------------------------------------------------------------------
//  Commands
// -----------------------------------------------------------------------------
void moveServos(const float s[JOINT_COUNT])
{
  float target[5] = { s[0], s[1], s[2], s[3], gripper };
  motion.moveTo(target, speedFactor);
}

bool moveToPoint(float x, float y, float z, float pitchDeg)
{
  Joints q;
  if (!inverseKinematics({ x, y, z }, degToRad(pitchDeg), ARM, q, true)) {
    Serial.println(F("ERROR: point is outside the arm's reach"));
    return false;
  }
  float s[JOINT_COUNT] = {
    jointToServo(0, radToDeg(q.base)), jointToServo(1, radToDeg(q.shoulder)),
    jointToServo(2, radToDeg(q.elbow)), jointToServo(3, radToDeg(q.wrist)) };
  if (!servosInLimits(s)) {
    Serial.print(F("ERROR: servo out of limits -> "));
    for (uint8_t i = 0; i < JOINT_COUNT; i++) { Serial.print(s[i], 1); Serial.print(' '); }
    Serial.println();
    return false;
  }
  moveServos(s);
  Serial.print(F("Moving. Servos: "));
  for (uint8_t i = 0; i < JOINT_COUNT; i++) { Serial.print(s[i], 1); Serial.print(' '); }
  Serial.println();
  return true;
}

void savePose(uint8_t waitX100ms)
{
  Pose p;
  for (uint8_t i = 0; i < 4; i++) p.servo[i] = (uint8_t)(motion.angle(i) + 0.5f);
  p.servo[4] = (uint8_t)gripper;
  p.wait = waitX100ms;
  if (poses.add(p, RECORD_CAPACITY)) {
    savePoses();
    Serial.print(F("Pose saved: ")); Serial.println(poses.count);
    digitalWrite(PIN_LED, HIGH);
  } else {
    Serial.println(F("Recording full"));
  }
}

void startPlayback(int repeat)
{
  if (poses.count == 0) { Serial.println(F("No saved poses")); return; }
  mode = MODE_PLAY;
  playIndex = 0; playRound = 0; playRepeat = repeat; waiting = false;
  Serial.print(F("Playing: ")); Serial.print(poses.count); Serial.println(F(" poses"));
  const Pose& p = poses.pose[0];
  float t[5] = { (float)p.servo[0], (float)p.servo[1], (float)p.servo[2], (float)p.servo[3], (float)p.servo[4] };
  motion.moveTo(t, speedFactor);
}

void playbackStep()
{
  if (!motion.done()) return;
  const Pose& current = poses.pose[playIndex];
  if (!waiting) { waiting = true; waitEnd = millis() + current.wait * 100UL; return; }
  if ((long)(millis() - waitEnd) < 0) return;
  waiting = false;

  playIndex++;
  if (playIndex >= poses.count) {
    playIndex = 0;
    playRound++;
    Serial.print(F("Round done: ")); Serial.println(playRound);
    if (playRepeat > 0 && playRound >= playRepeat) { mode = MODE_SERIAL; Serial.println(F("Playback finished")); return; }
  }
  const Pose& p = poses.pose[playIndex];
  gripper = p.servo[4];
  float t[5] = { (float)p.servo[0], (float)p.servo[1], (float)p.servo[2], (float)p.servo[3], (float)p.servo[4] };
  motion.moveTo(t, speedFactor);
}

void printStatus()
{
  Point p = currentPosition();
  Serial.print(F("Mode=")); Serial.print(MODE_NAME[mode]);
  Serial.print(F(" Servos:"));
  for (uint8_t i = 0; i < 5; i++) { Serial.print(' '); Serial.print(motion.angle(i), 0); }
  Serial.print(F("  Tip: x=")); Serial.print(p.x, 1);
  Serial.print(F(" y=")); Serial.print(p.y, 1);
  Serial.print(F(" z=")); Serial.print(p.z, 1);
  Serial.print(F("  Poses=")); Serial.println(poses.count);
}

// Pulls the numbers out of a line like "go 150 0 80 -90"
uint8_t parseNumbers(const char* s, float* out, uint8_t maxCount)
{
  uint8_t n = 0;
  while (*s && n < maxCount) {
    while (*s == ' ') s++;
    if (!*s) break;
    char* end;
    double v = strtod(s, &end);
    if (end == s) break;
    out[n++] = (float)v;
    s = end;
  }
  return n;
}

void handleCommand(char* s)
{
  float v[5];
  if (strncmp(s, "go ", 3) == 0) {
    uint8_t n = parseNumbers(s + 3, v, 4);
    if (n < 3) { Serial.println(F("Usage: go x y z [pitch]")); return; }
    mode = MODE_SERIAL;
    moveToPoint(v[0], v[1], v[2], n == 4 ? v[3] : -90.0f);
  } else if (strncmp(s, "joints ", 7) == 0) {
    if (parseNumbers(s + 7, v, 4) != 4) { Serial.println(F("Usage: joints s0 s1 s2 s3")); return; }
    mode = MODE_SERIAL;
    if (servosInLimits(v)) moveServos(v); else Serial.println(F("ERROR: servo out of limits"));
  } else if (strncmp(s, "grip ", 5) == 0) {
    if (strcmp(s + 5, "open") == 0) gripper = GRIPPER_OPEN;
    else if (strcmp(s + 5, "close") == 0) gripper = GRIPPER_CLOSED;
    else gripper = constrain(atof(s + 5), 0, 180);
    float s4[4] = { motion.angle(0), motion.angle(1), motion.angle(2), motion.angle(3) };
    moveServos(s4);
  } else if (strncmp(s, "speed ", 6) == 0) {
    speedFactor = constrain(atof(s + 6), 0.05, 3.0);
    Serial.print(F("Speed factor: ")); Serial.println(speedFactor, 2);
  } else if (strncmp(s, "save", 4) == 0) {
    float w = 5;
    parseNumbers(s + 4, &w, 1);
    savePose((uint8_t)constrain(w, 0, 255));
  } else if (strcmp(s, "list") == 0) {
    for (uint8_t i = 0; i < poses.count; i++) {
      Serial.print(i + 1); Serial.print(F(": "));
      for (uint8_t j = 0; j < 5; j++) { Serial.print(poses.pose[i].servo[j]); Serial.print(' '); }
      Serial.print(F(" wait=")); Serial.print(poses.pose[i].wait * 100); Serial.println(F(" ms"));
    }
  } else if (strcmp(s, "clear") == 0) {
    poses.clear(); savePoses(); Serial.println(F("Saved poses cleared"));
  } else if (strncmp(s, "play", 4) == 0) {
    float t = 0; parseNumbers(s + 4, &t, 1);
    startPlayback((int)t);
  } else if (strcmp(s, "stop") == 0) {
    mode = MODE_SERIAL; Serial.println(F("Stopped"));
  } else if (strcmp(s, "home") == 0) {
    mode = MODE_SERIAL; gripper = GRIPPER_OPEN; motion.moveTo(HOME_POSE, speedFactor);
  } else if (strcmp(s, "where") == 0) {
    printStatus();
  } else if (strcmp(s, "mode pot") == 0) {
    mode = MODE_POT; Serial.println(F("POT mode"));
  } else if (strcmp(s, "mode serial") == 0) {
    mode = MODE_SERIAL; Serial.println(F("SERIAL mode"));
  } else if (strcmp(s, "help") == 0) {
    Serial.println(F("go x y z [pitch] | joints a b c d | grip open/close/angle | speed 0.5"));
    Serial.println(F("save [wait x100ms] | list | clear | play [repeat] | stop | home | where | mode pot/serial"));
  } else {
    Serial.print(F("Unknown: ")); Serial.println(s);
  }
}

void readSerial()
{
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineLength) { line[lineLength] = 0; handleCommand(line); lineLength = 0; }
    } else if (lineLength < sizeof(line) - 1) line[lineLength++] = c;
  }
}

// Returns 1 on a short press, 2 on a long press (1 s)
uint8_t readButton(Button& b)
{
  bool d = digitalRead(b.pin);
  uint8_t result = 0;
  unsigned long now = millis();
  if (d == LOW && b.prev == HIGH) { b.pressedAt = now; b.longPress = false; }
  if (d == LOW && !b.longPress && now - b.pressedAt > 1000) { b.longPress = true; result = 2; }
  if (d == HIGH && b.prev == LOW && !b.longPress && now - b.pressedAt > 30) result = 1;
  b.prev = d;
  return result;
}

void handleButtons()
{
  uint8_t k = readButton(btnSave);
  if (k == 1) savePose(5);
  if (k == 2) { poses.clear(); savePoses(); Serial.println(F("Saved poses cleared")); }
  if (readButton(btnPlay) == 1) { if (mode == MODE_PLAY) mode = MODE_POT; else startPlayback(0); }
  if (readButton(btnGripper) == 1) gripper = (gripper == GRIPPER_OPEN) ? GRIPPER_CLOSED : GRIPPER_OPEN;
  if (readButton(btnMode) == 1) { mode = (mode == MODE_POT) ? MODE_SERIAL : MODE_POT; Serial.print(F("Mode: ")); Serial.println(MODE_NAME[mode]); }
}

// POT mode: filter the pots and apply them straight to the servos
float potFilter[JOINT_COUNT];
void potMode()
{
  float t[5];
  for (uint8_t i = 0; i < JOINT_COUNT; i++) {
    float target = map(analogRead(POT_PIN[i]), 0, 1023, SERVO_MIN[i], SERVO_MAX[i]);
    potFilter[i] += (target - potFilter[i]) * 0.15f;     // Low-pass filter: stops the jitter
    t[i] = potFilter[i];
  }
  t[4] = gripper;
  motion.jumpTo(t);
}

// -----------------------------------------------------------------------------
void setup()
{
  Serial.begin(SERIAL_BAUD);
  uint8_t buttonPins[] = { PIN_BTN_SAVE, PIN_BTN_PLAY, PIN_BTN_GRIPPER, PIN_BTN_MODE };
  for (uint8_t p : buttonPins) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  motion.begin(HOME_POSE);
  for (uint8_t i = 0; i < JOINT_COUNT; i++) potFilter[i] = HOME_POSE[i];
  loadPoses();
  Serial.print(F("Robot arm ready. Saved poses: ")); Serial.println(poses.count);
  Serial.println(F("Type 'help'."));
}

void loop()
{
  readSerial();
  handleButtons();
  digitalWrite(PIN_LED, mode == MODE_PLAY ? (millis() / 200) % 2 : (mode == MODE_POT));

  switch (mode) {
    case MODE_POT:    potMode(); break;
    case MODE_SERIAL: break;
    case MODE_PLAY:   playbackStep(); break;
  }
  motion.update();
}
