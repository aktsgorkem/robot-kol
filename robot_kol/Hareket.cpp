#include "Hareket.h"
#include "Kinematik.h"

static const uint8_t TUM_PINLER[5] = { SERVO_PIN[0], SERVO_PIN[1], SERVO_PIN[2], SERVO_PIN[3], PIN_KISKAC };

void Hareket::baslat(const float baslangic[5])
{
  for (uint8_t i = 0; i < 5; i++) {
    _simdiki[i] = _hedef[i] = _baslangic[i] = baslangic[i];
    _servo[i].attach(TUM_PINLER[i]);
  }
  yaz();
}

void Hareket::yaz()
{
  for (uint8_t i = 0; i < 5; i++) _servo[i].write((int)(_simdiki[i] + 0.5f));
}

void Hareket::hedefle(const float hedef[5], float hizCarpani)
{
  float enBuyuk = 0;
  for (uint8_t i = 0; i < 5; i++) {
    _baslangic[i] = _simdiki[i];
    _hedef[i] = hedef[i];
    float fark = fabs(_hedef[i] - _baslangic[i]);
    if (fark > enBuyuk) enBuyuk = fark;
  }
  // En çok dönecek ekleme göre süre: hepsi aynı anda varır
  float hiz = MAKS_HIZ_DERECE_S * (hizCarpani > 0.05f ? hizCarpani : 0.05f);
  // smoothstep'in en yüksek hızı ortalamanın 1.5 katı -> süreyi buna göre uzat
  _sure = (unsigned long)(enBuyuk / hiz * 1500.0f);
  if (_sure < 50) _sure = 50;
  _baslamaZamani = millis();
  _hareketli = true;
}

bool Hareket::guncelle()
{
  if (!_hareketli) return false;
  unsigned long simdi = millis();
  if (simdi - _sonGuncelleme < GUNCELLEME_MS) return true;
  _sonGuncelleme = simdi;

  float t = (float)(simdi - _baslamaZamani) / (float)_sure;
  float s = yumusakGecis(t);
  for (uint8_t i = 0; i < 5; i++)
    _simdiki[i] = _baslangic[i] + (_hedef[i] - _baslangic[i]) * s;
  yaz();
  if (t >= 1.0f) _hareketli = false;
  return _hareketli;
}

void Hareket::hemenGit(const float hedef[5])
{
  for (uint8_t i = 0; i < 5; i++) _simdiki[i] = _hedef[i] = hedef[i];
  _hareketli = false;
  yaz();
}
