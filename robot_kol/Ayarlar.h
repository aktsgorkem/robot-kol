// =============================================================================
//  ROBOT KOL – Ayarlar.h  (Arduino Uno + 5 servo: 4 eksen + kıskaç)
// =============================================================================
#pragma once
#include <Arduino.h>

// ---------------- Servo pinleri ----------------
const uint8_t EKLEM_SAYISI = 4;                 // taban, omuz, dirsek, bilek
const uint8_t SERVO_PIN[EKLEM_SAYISI] = { 3, 5, 6, 9 };
const uint8_t PIN_KISKAC = 10;

// ---------------- Elle kontrol (teach) ----------------
const uint8_t POT_PIN[EKLEM_SAYISI] = { A0, A1, A2, A3 };
const uint8_t PIN_BTN_KAYDET = 2;     // Kısa: pozu kaydet, uzun (1 sn): kayıtları sil
const uint8_t PIN_BTN_OYNAT  = 4;     // Kayıtlı hareketi oynat / durdur
const uint8_t PIN_BTN_KISKAC = 7;     // Kıskaç aç/kapa
const uint8_t PIN_BTN_MOD    = 8;     // POT modu <-> SERİ mod
const uint8_t PIN_LED = 13;

// ---------------- Mekanik ölçüler (mm) – kendi kolunu ölçüp güncelle ----------------
const float L1 = 70.0f;    // Zeminden omuz eksenine yükseklik
const float L2 = 105.0f;   // Omuz – dirsek
const float L3 = 98.0f;    // Dirsek – bilek
const float L4 = 60.0f;    // Bilek – kıskaç ucu

// ---------------- Servo eşleme: servo_açısı = merkez + yon * eklem_açısı ----------------
// Eklem açıları (derece):
//   taban  : 0 = ileri (x ekseni), + sola
//   omuz   : 0 = yatay ileri, 90 = dik yukarı
//   dirsek : 0 = düz, negatif = aşağı bükülü (dirsek yukarıda kalır)
//   bilek  : 0 = önkol doğrultusunda
const float SERVO_MERKEZ[EKLEM_SAYISI] = { 90, 0, 180, 90 };
const int8_t SERVO_YON[EKLEM_SAYISI]   = { 1, 1, 1, 1 };
const uint8_t SERVO_MIN[EKLEM_SAYISI]  = { 0, 10, 20, 0 };    // Mekanik sınırlar
const uint8_t SERVO_MAX[EKLEM_SAYISI]  = { 180, 170, 180, 180 };
const uint8_t KISKAC_ACIK = 40, KISKAC_KAPALI = 110;

// ---------------- Hareket ----------------
const float MAKS_HIZ_DERECE_S = 90.0f;   // En hızlı eklemin hızı
const unsigned long GUNCELLEME_MS = 15;  // Servo güncelleme periyodu
const uint8_t KAYIT_KAPASITE = 30;       // EEPROM'a sığan poz sayısı
const long SERI_HIZ = 115200;
