// =============================================================================
//  Kinematik.h – İleri ve ters kinematik (donanımsız, bilgisayarda test edilir)
//  Koordinatlar mm, açılar radyan. Orijin: tabanın zemindeki merkezi.
// =============================================================================
#pragma once

struct Nokta { float x, y, z; };
struct Eklemler { float taban, omuz, dirsek, bilek; };   // radyan

struct KolOlculeri { float L1, L2, L3, L4; };

// Eklem açılarından kıskaç ucunun konumu
Nokta ileriKinematik(const Eklemler& q, const KolOlculeri& k);

// Uç noktası (x,y,z) ve kıskaç eğimi (radyan, 0 = yatay, -90° = aşağı bakar) için eklem açıları.
// Ulaşılamıyorsa false döner. dirsekYukari=true: dirsek yukarıda (masaya çarpmaz).
bool tersKinematik(const Nokta& p, float egim, const KolOlculeri& k, Eklemler& q, bool dirsekYukari = true);

// İki poz arasında yumuşak geçiş için 0..1 → 0..1 eğrisi (yavaş başla, hızlan, yavaş dur)
float yumusakGecis(float t);

float dereceRadyan(float d);
float radyanDerece(float r);
