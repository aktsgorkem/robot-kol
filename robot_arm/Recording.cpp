#include "Recording.h"

bool PoseList::add(const Pose& p, uint8_t capacity)
{
  if (count >= capacity || count >= 30) return false;
  pose[count++] = p;
  return true;
}

uint8_t PoseList::checksum() const
{
  uint8_t s = count;
  for (uint8_t i = 0; i < count; i++) {
    const uint8_t* b = (const uint8_t*)&pose[i];
    for (uint8_t j = 0; j < sizeof(Pose); j++) s = (uint8_t)((s << 1) | (s >> 7)) ^ b[j];  // rotate + XOR
  }
  return s;
}
