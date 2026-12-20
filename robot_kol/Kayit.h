// Kaydedilen pozlar: RAM'de dizi, EEPROM'da kalıcı kopya
#pragma once
#include <stdint.h>

struct Poz {
  uint8_t servo[5];      // 4 eklem + kıskaç (servo açısı, derece)
  uint8_t bekleme;       // Bu pozda bekleme (x100 ms)
};

struct KayitListesi {
  Poz poz[30];
  uint8_t adet = 0;
  bool ekle(const Poz& p, uint8_t kapasite);
  void temizle() { adet = 0; }
  uint8_t checksum() const;
};
