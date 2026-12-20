// =============================================================================
//  Hareket.h – Bütün servoları aynı anda başlayıp aynı anda bitecek şekilde
//  yumuşak hareket ettirir (bloklamaz, her loop'ta guncelle() çağrılır).
// =============================================================================
#pragma once
#include <Arduino.h>
#include <Servo.h>
#include "Ayarlar.h"

class Hareket {
public:
  void baslat(const float baslangic[5]);
  void hedefle(const float hedef[5], float hizCarpani = 1.0f);  // hedef: servo açıları
  bool guncelle();                     // true: hareket sürüyor
  bool bitti() const { return !_hareketli; }
  float aci(uint8_t i) const { return _simdiki[i]; }
  void hemenGit(const float hedef[5]); // Yumuşatmadan (pot modu)

private:
  Servo _servo[5];
  float _baslangic[5], _hedef[5], _simdiki[5];
  unsigned long _baslamaZamani = 0, _sure = 0, _sonGuncelleme = 0;
  bool _hareketli = false;
  void yaz();
};
