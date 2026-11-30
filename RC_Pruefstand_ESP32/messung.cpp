#include "messung.h"

void IRAM_ATTR Messung::puls(uint32_t jetzt) {
  if (zustand == BEREIT) return;
  uint32_t luecke = jetzt - letzterPuls;
  letzterPuls = jetzt;
  if (zustand == SCHARF && (zaehler == 0 || luecke > START_LUECKE_US)) {
    t0 = jetzt; fensterStart = jetzt; zaehler = 1;
    return;
  }
  zaehler = zaehler + 1;
  if (zaehler % FENSTER != 1) return;  // Fenster endet bei Impuls FENSTER+1, 2*FENSTER+1, ...
  uint32_t dt = jetzt - fensterStart;
  fensterStart = jetzt;
  zustand = LAEUFT;
  uint32_t mitte = jetzt - dt / 2 - t0;   // Durchschnittsgeschwindigkeit gilt für die Fenstermitte
  if (mitte == 0) mitte = 1;
  for (int k = 0; k < ANZ_MARKEN; k++) {
    uint32_t S = schwelle[k];
    if (markeUs[k] || dt > S) continue;
    markeUs[k] = mitte;
    // Geschwindigkeit (~1/dt) zwischen den Fenstermitten linear interpolieren
    if (vorDt > S && vorDt > dt) {
      uint64_t anteil = (uint64_t)dt * (vorDt - S) * 1024 / ((uint64_t)S * (vorDt - dt));  // 0..1024
      markeUs[k] = vorMitte + (uint32_t)(anteil * (mitte - vorMitte) / 1024);
    }
  }
  if (dt < minDt) { minDt = dt; maxUs = mitte; }
  vorDt = dt; vorMitte = mitte;
}
