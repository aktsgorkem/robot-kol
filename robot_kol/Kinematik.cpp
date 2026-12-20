#include "Kinematik.h"
#include <math.h>

float dereceRadyan(float d) { return d * 0.017453292519943295f; }
float radyanDerece(float r) { return r * 57.29577951308232f; }

Nokta ileriKinematik(const Eklemler& q, const KolOlculeri& k)
{
  float a1 = q.omuz;
  float a2 = q.omuz + q.dirsek;
  float a3 = q.omuz + q.dirsek + q.bilek;
  float r = k.L2 * cosf(a1) + k.L3 * cosf(a2) + k.L4 * cosf(a3);   // yatay uzaklık
  float z = k.L1 + k.L2 * sinf(a1) + k.L3 * sinf(a2) + k.L4 * sinf(a3);
  return { r * cosf(q.taban), r * sinf(q.taban), z };
}

bool tersKinematik(const Nokta& p, float egim, const KolOlculeri& k, Eklemler& q, bool dirsekYukari)
{
  // 1) Taban açısı: üstten bakınca noktanın yönü
  q.taban = atan2f(p.y, p.x);
  float r = sqrtf(p.x * p.x + p.y * p.y);
  float z = p.z - k.L1;

  // 2) Bilek noktası: uç noktasından kıskaç boyu kadar geri git
  float rw = r - k.L4 * cosf(egim);
  float zw = z - k.L4 * sinf(egim);

  // 3) Omuz-dirsek-bilek üçgeni: kosinüs teoremi
  float D = (rw * rw + zw * zw - k.L2 * k.L2 - k.L3 * k.L3) / (2.0f * k.L2 * k.L3);
  if (D > 1.0f || D < -1.0f) return false;                 // Çok uzak ya da çok yakın
  float s = sqrtf(1.0f - D * D);
  q.dirsek = atan2f(dirsekYukari ? -s : s, D);

  // 4) Omuz açısı
  q.omuz = atan2f(zw, rw) - atan2f(k.L3 * sinf(q.dirsek), k.L2 + k.L3 * cosf(q.dirsek));

  // 5) Bilek: toplam açı kıskaç eğimine eşit olsun
  q.bilek = egim - q.omuz - q.dirsek;
  return true;
}

float yumusakGecis(float t)
{
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  return t * t * (3.0f - 2.0f * t);        // smoothstep: hız başta ve sonda sıfır
}
