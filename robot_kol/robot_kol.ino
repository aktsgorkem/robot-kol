// =============================================================================
//  4 EKSENLİ ROBOT KOL – Arduino Uno
//    * POT modu   : 4 potansiyometre ile elle sür, butonla pozları kaydet (teach)
//    * SERİ mod   : bilgisayardan "git 150 0 80" gibi koordinat komutları (ters kinematik)
//    * OYNAT      : kaydedilen pozları sırayla, yumuşak geçişlerle tekrar oynatır
//  Kayıtlar EEPROM'da saklanır, elektrik gidince silinmez.
// =============================================================================
#include <EEPROM.h>
#include "Ayarlar.h"
#include "Kinematik.h"
#include "Hareket.h"
#include "Kayit.h"

const KolOlculeri KOL = { L1, L2, L3, L4 };
const float EV_POZU[5] = { 90, 90, 90, 90, KISKAC_ACIK };   // Dik duruş

enum Mod { MOD_POT, MOD_SERI, MOD_OYNAT };
const char* MOD_ADI[] = { "POT", "SERI", "OYNAT" };
Mod mod = MOD_SERI;

Hareket hareket;
KayitListesi kayitlar;
float kiskac = KISKAC_ACIK;
float hizCarpani = 1.0f;

// Oynatma
uint8_t oynatIndex = 0;
int oynatTekrar = 0;           // 0 = sonsuz
int oynatTur = 0;
bool beklemede = false;
unsigned long beklemeBitis = 0;

// Butonlar
struct Buton { uint8_t pin; bool onceki; unsigned long basma; bool uzun; };
Buton btnKaydet = { PIN_BTN_KAYDET, HIGH, 0, false };
Buton btnOynat  = { PIN_BTN_OYNAT,  HIGH, 0, false };
Buton btnKiskac = { PIN_BTN_KISKAC, HIGH, 0, false };
Buton btnMod    = { PIN_BTN_MOD,    HIGH, 0, false };

char satir[40];
uint8_t satirUzunluk = 0;

// -----------------------------------------------------------------------------
//  Eklem açısı (derece) <-> servo açısı dönüşümü
// -----------------------------------------------------------------------------
float eklemdenServo(uint8_t i, float eklemDerece) { return SERVO_MERKEZ[i] + SERVO_YON[i] * eklemDerece; }
float servodanEklem(uint8_t i, float servoAci)    { return (servoAci - SERVO_MERKEZ[i]) * SERVO_YON[i]; }

bool servoSinirIcinde(const float s[EKLEM_SAYISI])
{
  for (uint8_t i = 0; i < EKLEM_SAYISI; i++)
    if (s[i] < SERVO_MIN[i] || s[i] > SERVO_MAX[i]) return false;
  return true;
}

Nokta mevcutKonum()
{
  Eklemler q = {
    dereceRadyan(servodanEklem(0, hareket.aci(0))), dereceRadyan(servodanEklem(1, hareket.aci(1))),
    dereceRadyan(servodanEklem(2, hareket.aci(2))), dereceRadyan(servodanEklem(3, hareket.aci(3))) };
  return ileriKinematik(q, KOL);
}

// -----------------------------------------------------------------------------
//  EEPROM: [0]=imza 0xA7, [1]=adet, [2]=checksum, [3..]=pozlar
// -----------------------------------------------------------------------------
void kayitlariKaydet()
{
  EEPROM.update(0, 0xA7);
  EEPROM.update(1, kayitlar.adet);
  EEPROM.update(2, kayitlar.checksum());
  for (uint8_t i = 0; i < kayitlar.adet; i++) EEPROM.put(3 + i * sizeof(Poz), kayitlar.poz[i]);
}

void kayitlariYukle()
{
  if (EEPROM.read(0) != 0xA7) return;
  uint8_t adet = EEPROM.read(1);
  if (adet > KAYIT_KAPASITE) return;
  kayitlar.adet = adet;
  for (uint8_t i = 0; i < adet; i++) EEPROM.get(3 + i * sizeof(Poz), kayitlar.poz[i]);
  if (EEPROM.read(2) != kayitlar.checksum()) { kayitlar.temizle(); Serial.println(F("Kayitlar bozuk, silindi")); }
}

// -----------------------------------------------------------------------------
//  Komut fonksiyonları
// -----------------------------------------------------------------------------
void servolaraGit(const float s[EKLEM_SAYISI])
{
  float hedef[5] = { s[0], s[1], s[2], s[3], kiskac };
  hareket.hedefle(hedef, hizCarpani);
}

bool koordinataGit(float x, float y, float z, float egimDerece)
{
  Eklemler q;
  if (!tersKinematik({ x, y, z }, dereceRadyan(egimDerece), KOL, q, true)) {
    Serial.println(F("HATA: nokta kolun erisim alaninin disinda"));
    return false;
  }
  float s[EKLEM_SAYISI] = {
    eklemdenServo(0, radyanDerece(q.taban)), eklemdenServo(1, radyanDerece(q.omuz)),
    eklemdenServo(2, radyanDerece(q.dirsek)), eklemdenServo(3, radyanDerece(q.bilek)) };
  if (!servoSinirIcinde(s)) {
    Serial.print(F("HATA: servo sinir disi -> "));
    for (uint8_t i = 0; i < EKLEM_SAYISI; i++) { Serial.print(s[i], 1); Serial.print(' '); }
    Serial.println();
    return false;
  }
  servolaraGit(s);
  Serial.print(F("Gidiliyor. Servo: "));
  for (uint8_t i = 0; i < EKLEM_SAYISI; i++) { Serial.print(s[i], 1); Serial.print(' '); }
  Serial.println();
  return true;
}

void pozKaydet(uint8_t beklemeX100ms)
{
  Poz p;
  for (uint8_t i = 0; i < 4; i++) p.servo[i] = (uint8_t)(hareket.aci(i) + 0.5f);
  p.servo[4] = (uint8_t)kiskac;
  p.bekleme = beklemeX100ms;
  if (kayitlar.ekle(p, KAYIT_KAPASITE)) {
    kayitlariKaydet();
    Serial.print(F("Poz kaydedildi: ")); Serial.println(kayitlar.adet);
    digitalWrite(PIN_LED, HIGH);
  } else {
    Serial.println(F("Kayit dolu"));
  }
}

void oynatmayiBaslat(int tekrar)
{
  if (kayitlar.adet == 0) { Serial.println(F("Kayitli poz yok")); return; }
  mod = MOD_OYNAT;
  oynatIndex = 0; oynatTur = 0; oynatTekrar = tekrar; beklemede = false;
  Serial.print(F("Oynatiliyor: ")); Serial.print(kayitlar.adet); Serial.println(F(" poz"));
  const Poz& p = kayitlar.poz[0];
  float h[5] = { (float)p.servo[0], (float)p.servo[1], (float)p.servo[2], (float)p.servo[3], (float)p.servo[4] };
  hareket.hedefle(h, hizCarpani);
}

void oynatmaAdimi()
{
  if (!hareket.bitti()) return;
  const Poz& simdiki = kayitlar.poz[oynatIndex];
  if (!beklemede) { beklemede = true; beklemeBitis = millis() + simdiki.bekleme * 100UL; return; }
  if ((long)(millis() - beklemeBitis) < 0) return;
  beklemede = false;

  oynatIndex++;
  if (oynatIndex >= kayitlar.adet) {
    oynatIndex = 0;
    oynatTur++;
    Serial.print(F("Tur bitti: ")); Serial.println(oynatTur);
    if (oynatTekrar > 0 && oynatTur >= oynatTekrar) { mod = MOD_SERI; Serial.println(F("Oynatma bitti")); return; }
  }
  const Poz& p = kayitlar.poz[oynatIndex];
  kiskac = p.servo[4];
  float h[5] = { (float)p.servo[0], (float)p.servo[1], (float)p.servo[2], (float)p.servo[3], (float)p.servo[4] };
  hareket.hedefle(h, hizCarpani);
}

void durumYaz()
{
  Nokta p = mevcutKonum();
  Serial.print(F("Mod=")); Serial.print(MOD_ADI[mod]);
  Serial.print(F(" Servo:"));
  for (uint8_t i = 0; i < 5; i++) { Serial.print(' '); Serial.print(hareket.aci(i), 0); }
  Serial.print(F("  Uc: x=")); Serial.print(p.x, 1);
  Serial.print(F(" y=")); Serial.print(p.y, 1);
  Serial.print(F(" z=")); Serial.print(p.z, 1);
  Serial.print(F("  Kayit=")); Serial.println(kayitlar.adet);
}

// "git 150 0 80 -90" gibi satırdan sayıları ayıklar
uint8_t sayilariAyikla(const char* s, float* dizi, uint8_t enFazla)
{
  uint8_t n = 0;
  while (*s && n < enFazla) {
    while (*s == ' ') s++;
    if (!*s) break;
    char* son;
    double v = strtod(s, &son);
    if (son == s) break;
    dizi[n++] = (float)v;
    s = son;
  }
  return n;
}

void komutIsle(char* s)
{
  float v[5];
  if (strncmp(s, "git ", 4) == 0) {
    uint8_t n = sayilariAyikla(s + 4, v, 4);
    if (n < 3) { Serial.println(F("Kullanim: git x y z [egim]")); return; }
    mod = MOD_SERI;
    koordinataGit(v[0], v[1], v[2], n == 4 ? v[3] : -90.0f);
  } else if (strncmp(s, "eklem ", 6) == 0) {
    if (sayilariAyikla(s + 6, v, 4) != 4) { Serial.println(F("Kullanim: eklem s0 s1 s2 s3")); return; }
    mod = MOD_SERI;
    if (servoSinirIcinde(v)) servolaraGit(v); else Serial.println(F("HATA: servo sinir disi"));
  } else if (strncmp(s, "kiskac ", 7) == 0) {
    if (strcmp(s + 7, "ac") == 0) kiskac = KISKAC_ACIK;
    else if (strcmp(s + 7, "kapa") == 0) kiskac = KISKAC_KAPALI;
    else kiskac = constrain(atof(s + 7), 0, 180);
    float s4[4] = { hareket.aci(0), hareket.aci(1), hareket.aci(2), hareket.aci(3) };
    servolaraGit(s4);
  } else if (strncmp(s, "hiz ", 4) == 0) {
    hizCarpani = constrain(atof(s + 4), 0.05, 3.0);
    Serial.print(F("Hiz carpani: ")); Serial.println(hizCarpani, 2);
  } else if (strncmp(s, "kaydet", 6) == 0) {
    float b = 5;
    sayilariAyikla(s + 6, &b, 1);
    pozKaydet((uint8_t)constrain(b, 0, 255));
  } else if (strcmp(s, "liste") == 0) {
    for (uint8_t i = 0; i < kayitlar.adet; i++) {
      Serial.print(i + 1); Serial.print(F(": "));
      for (uint8_t j = 0; j < 5; j++) { Serial.print(kayitlar.poz[i].servo[j]); Serial.print(' '); }
      Serial.print(F(" bekle=")); Serial.print(kayitlar.poz[i].bekleme * 100); Serial.println(F(" ms"));
    }
  } else if (strcmp(s, "sil") == 0) {
    kayitlar.temizle(); kayitlariKaydet(); Serial.println(F("Kayitlar silindi"));
  } else if (strncmp(s, "oynat", 5) == 0) {
    float t = 0; sayilariAyikla(s + 5, &t, 1);
    oynatmayiBaslat((int)t);
  } else if (strcmp(s, "dur") == 0) {
    mod = MOD_SERI; Serial.println(F("Durduruldu"));
  } else if (strcmp(s, "ev") == 0) {
    mod = MOD_SERI; kiskac = KISKAC_ACIK; hareket.hedefle(EV_POZU, hizCarpani);
  } else if (strcmp(s, "konum") == 0) {
    durumYaz();
  } else if (strcmp(s, "mod pot") == 0) {
    mod = MOD_POT; Serial.println(F("POT modu"));
  } else if (strcmp(s, "mod seri") == 0) {
    mod = MOD_SERI; Serial.println(F("SERI mod"));
  } else if (strcmp(s, "yardim") == 0) {
    Serial.println(F("git x y z [egim] | eklem a b c d | kiskac ac/kapa/aci | hiz 0.5"));
    Serial.println(F("kaydet [bekleme x100ms] | liste | sil | oynat [tekrar] | dur | ev | konum | mod pot/seri"));
  } else {
    Serial.print(F("Bilinmeyen: ")); Serial.println(s);
  }
}

void seriOku()
{
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (satirUzunluk) { satir[satirUzunluk] = 0; komutIsle(satir); satirUzunluk = 0; }
    } else if (satirUzunluk < sizeof(satir) - 1) satir[satirUzunluk++] = c;
  }
}

// Kısa basışta 1, uzun basışta (1 sn) 2 döner
uint8_t butonOku(Buton& b)
{
  bool d = digitalRead(b.pin);
  uint8_t sonuc = 0;
  unsigned long simdi = millis();
  if (d == LOW && b.onceki == HIGH) { b.basma = simdi; b.uzun = false; }
  if (d == LOW && !b.uzun && simdi - b.basma > 1000) { b.uzun = true; sonuc = 2; }
  if (d == HIGH && b.onceki == LOW && !b.uzun && simdi - b.basma > 30) sonuc = 1;
  b.onceki = d;
  return sonuc;
}

void butonlar()
{
  uint8_t k = butonOku(btnKaydet);
  if (k == 1) pozKaydet(5);
  if (k == 2) { kayitlar.temizle(); kayitlariKaydet(); Serial.println(F("Kayitlar silindi")); }
  if (butonOku(btnOynat) == 1) { if (mod == MOD_OYNAT) mod = MOD_POT; else oynatmayiBaslat(0); }
  if (butonOku(btnKiskac) == 1) kiskac = (kiskac == KISKAC_ACIK) ? KISKAC_KAPALI : KISKAC_ACIK;
  if (butonOku(btnMod) == 1) { mod = (mod == MOD_POT) ? MOD_SERI : MOD_POT; Serial.print(F("Mod: ")); Serial.println(MOD_ADI[mod]); }
}

// POT modu: potları filtreleyip servolara doğrudan uygula
float potFiltre[EKLEM_SAYISI];
void potModu()
{
  float h[5];
  for (uint8_t i = 0; i < EKLEM_SAYISI; i++) {
    float hedef = map(analogRead(POT_PIN[i]), 0, 1023, SERVO_MIN[i], SERVO_MAX[i]);
    potFiltre[i] += (hedef - potFiltre[i]) * 0.15f;     // Alçak geçiren filtre: titremeyi önler
    h[i] = potFiltre[i];
  }
  h[4] = kiskac;
  hareket.hemenGit(h);
}

// -----------------------------------------------------------------------------
void setup()
{
  Serial.begin(SERI_HIZ);
  uint8_t butonPinleri[] = { PIN_BTN_KAYDET, PIN_BTN_OYNAT, PIN_BTN_KISKAC, PIN_BTN_MOD };
  for (uint8_t p : butonPinleri) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  hareket.baslat(EV_POZU);
  for (uint8_t i = 0; i < EKLEM_SAYISI; i++) potFiltre[i] = EV_POZU[i];
  kayitlariYukle();
  Serial.print(F("Robot kol hazir. Kayitli poz: ")); Serial.println(kayitlar.adet);
  Serial.println(F("'yardim' yaz."));
}

void loop()
{
  seriOku();
  butonlar();
  digitalWrite(PIN_LED, mod == MOD_OYNAT ? (millis() / 200) % 2 : (mod == MOD_POT));

  switch (mod) {
    case MOD_POT:   potModu(); break;
    case MOD_SERI:  break;
    case MOD_OYNAT: oynatmaAdimi(); break;
  }
  hareket.guncelle();
}
