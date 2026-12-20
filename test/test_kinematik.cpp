// Kinematik ve kayıt testleri. Çalıştırmak için: ./testleri_calistir.sh
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include "Kinematik.h"
#include "Kayit.h"

int hata = 0;
#define KONTROL(x, m) do { if(!(x)) { printf("HATA: %s\n", m); hata++; } else printf("  ok: %s\n", m); } while(0)
const KolOlculeri K = { 70, 105, 98, 60 };

float uzaklik(Nokta a, Nokta b) { return sqrtf((a.x-b.x)*(a.x-b.x) + (a.y-b.y)*(a.y-b.y) + (a.z-b.z)*(a.z-b.z)); }

int main()
{
  printf("Ileri kinematik\n");
  Eklemler duz = { 0, 0, 0, 0 };
  Nokta p = ileriKinematik(duz, K);
  KONTROL(fabsf(p.x - 263) < 0.01f && fabsf(p.z - 70) < 0.01f, "Kol yatay uzanmış: x = L2+L3+L4 = 263, z = L1");
  Eklemler dik = { 0, dereceRadyan(90), 0, 0 };
  p = ileriKinematik(dik, K);
  KONTROL(fabsf(p.x) < 0.01f && fabsf(p.z - 333) < 0.01f, "Kol dik: z = 70+263 = 333");
  Eklemler sol = { dereceRadyan(90), 0, 0, 0 };
  p = ileriKinematik(sol, K);
  KONTROL(fabsf(p.y - 263) < 0.01f && fabsf(p.x) < 0.01f, "Taban 90 derece: kol y ekseninde");

  printf("Ters kinematik -> ileri kinematik (gidis-donus)\n");
  int basarili = 0, denenen = 0;
  srand(42);
  for (int i = 0; i < 2000; i++) {
    Nokta hedef = { (float)(rand() % 300 - 150), (float)(rand() % 300 - 150), (float)(rand() % 250) };
    float egim = dereceRadyan((float)(rand() % 180 - 90));
    Eklemler q;
    if (!tersKinematik(hedef, egim, K, q)) continue;
    denenen++;
    Nokta bulunan = ileriKinematik(q, K);
    float toplamEgim = q.omuz + q.dirsek + q.bilek;
    if (uzaklik(hedef, bulunan) < 0.05f && fabsf(toplamEgim - egim) < 1e-3f) basarili++;
  }
  printf("  %d erisilebilir noktanin %d tanesi 0.05 mm hassasiyetle dogrulandi\n", denenen, basarili);
  KONTROL(denenen > 300 && basarili == denenen, "Butun erisilebilir noktalar dogru");

  Eklemler q;
  KONTROL(!tersKinematik({ 400, 0, 70 }, 0, K, q), "Çok uzak nokta reddedilir");
  KONTROL(tersKinematik({ 150, 0, 80 }, dereceRadyan(-90), K, q), "150,0,80 aşağı bakarak erişilebilir");
  KONTROL(q.dirsek < 0, "Dirsek yukarıda çözüm (dirsek açısı negatif)");
  float s1 = radyanDerece(q.omuz), s2 = 180 + radyanDerece(q.dirsek), s3 = 90 + radyanDerece(q.bilek);
  printf("  servo: omuz=%.1f dirsek=%.1f bilek=%.1f\n", s1, s2, s3);
  KONTROL(s1 >= 10 && s1 <= 170 && s2 >= 20 && s2 <= 180 && s3 >= 0 && s3 <= 180,
          "Örnek komutun servo açıları mekanik sınırlar içinde");

  printf("Yumusak gecis\n");
  KONTROL(yumusakGecis(0) == 0 && yumusakGecis(1) == 1 && fabsf(yumusakGecis(0.5f) - 0.5f) < 1e-6f, "0, 0.5, 1 noktaları");
  KONTROL(yumusakGecis(0.1f) < 0.1f && yumusakGecis(0.9f) > 0.9f, "Başta ve sonda yavaş");

  printf("Kayit listesi\n");
  KayitListesi k;
  Poz p1 = { { 90, 90, 90, 90, 40 }, 5 };
  for (int i = 0; i < 3; i++) k.ekle(p1, 3);
  KONTROL(k.adet == 3 && !k.ekle(p1, 3), "Kapasite dolunca eklemez");
  uint8_t c1 = k.checksum();
  k.poz[1].servo[2] = 91;
  KONTROL(k.checksum() != c1, "Tek bayt değişince checksum değişir");

  printf(hata ? "\n%d TEST BASARISIZ\n" : "\nTUM TESTLER GECTI\n", hata);
  return hata != 0;
}
