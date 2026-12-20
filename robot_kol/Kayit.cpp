#include "Kayit.h"

bool KayitListesi::ekle(const Poz& p, uint8_t kapasite)
{
  if (adet >= kapasite || adet >= 30) return false;
  poz[adet++] = p;
  return true;
}

uint8_t KayitListesi::checksum() const
{
  uint8_t s = adet;
  for (uint8_t i = 0; i < adet; i++) {
    const uint8_t* b = (const uint8_t*)&poz[i];
    for (uint8_t j = 0; j < sizeof(Poz); j++) s = (uint8_t)((s << 1) | (s >> 7)) ^ b[j];  // döndür + XOR
  }
  return s;
}
