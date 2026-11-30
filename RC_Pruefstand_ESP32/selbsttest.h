// Selbsttest der Messlogik mit synthetischen Impulsen.
// Läuft auf dem Board beim Start, wenn SELBSTTEST 1 gesetzt ist (Ausgabe im Serial Monitor).
#pragma once
#include "messung.h"

#define PRUEF(b) do { if (!(b)) { Serial.printf("FEHLER Zeile %d: %s\n", __LINE__, #b); ok = false; } } while (0)

// Konstante Beschleunigung a (m/s²) aus dem Stand bis vEnde (m/s), Impulse ab startUs.
static void testRampe(Messung& m, uint32_t startUs, double a, double vEnde) {
  const double d = UMFANG_M / PPR, sEnde = vEnde * vEnde / (2 * a);
  for (uint32_t n = 0; n * d <= sEnde; n++) m.puls(startUs + (uint32_t)(sqrt(2.0 * n * d / a) * 1e6));
}

static bool nahe(uint32_t ist, uint32_t soll, uint32_t tol) { return ist + tol >= soll && ist <= soll + tol; }

bool selbsttest() {
  bool ok = true;
  const double A = 30 / 3.6;  // 0 -> 30 km/h in 1,0 s

  { // Rampe 0-30 km/h: Marken bei k/6 s
    Messung m; m.scharfSchalten();
    testRampe(m, 5000, A, 30 / 3.6);
    PRUEF(m.zustand == LAEUFT);
    for (int k = 0; k < ANZ_MARKEN; k++) PRUEF(nahe(m.markeUs[k], (k + 1) * 1000000UL / 6, 2000));  // Ziel: besser als 10 ms
    PRUEF(m.maxKmh() > 29 && m.maxKmh() <= 30.01f);
  }
  { // nur bis 12 km/h: 15/20/25 nicht erreicht
    Messung m; m.scharfSchalten();
    testRampe(m, 5000, A, 12 / 3.6);
    PRUEF(m.markeUs[1] != 0);
    PRUEF(m.markeUs[2] == 0 && m.markeUs[3] == 0 && m.markeUs[4] == 0);
  }
  { // Zittern vor dem Start verschiebt t0 nicht
    Messung m; m.scharfSchalten();
    m.puls(1000);
    testRampe(m, 201000, A, 30 / 3.6);
    PRUEF(nahe(m.markeUs[0], 1000000UL / 6, 10000));
  }
  { // ohne Start wird nichts aufgezeichnet
    Messung m;
    testRampe(m, 5000, A, 30 / 3.6);
    PRUEF(m.zustand == BEREIT && m.markeUs[0] == 0);
  }
  { // nur Zittern: bleibt scharf
    Messung m; m.scharfSchalten();
    for (uint32_t i = 0; i < 20; i++) m.puls(1000 + i * 100000);
    PRUEF(m.zustand == SCHARF);
  }
  { // 5 km/h-Schwelle
    PRUEF(nahe(schwelleDt(5), 13572, 2));
  }
  { // JSON-Text: escapen und kürzen
    PRUEF(jsonText("a\"b\\c") == "\"a\\\"b\\\\c\"");
    PRUEF(jsonText(String("xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx")) == "\"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\"");
    PRUEF(jsonText("Zeile\nneu") == "\"Zeileneu\"");
  }

  Serial.println(ok ? "SELBSTTEST OK" : "SELBSTTEST FEHLGESCHLAGEN");
  return ok;
}
