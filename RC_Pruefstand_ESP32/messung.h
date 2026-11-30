// Messlogik des Prüfstands: Zeitmarken 0-5 ... 0-25 km/h und 0-max.
// puls() wird bei jedem Encoder-Impuls aus der ISR aufgerufen und rechnet nur mit Ganzzahlen.
#pragma once
#include <Arduino.h>

#define PPR 600
#define ROLLEN_DURCHMESSER_MM 60.0

constexpr double UMFANG_M = PI * ROLLEN_DURCHMESSER_MM / 1000.0;
constexpr int ANZ_MARKEN = 5;                  // 5, 10, 15, 20, 25 km/h
constexpr uint32_t FENSTER = 60;               // Impulse pro Geschwindigkeitsfenster (1/10 Umdrehung)
constexpr uint32_t START_LUECKE_US = 50000;    // längere Pause vor dem Losfahren = Zittern, t0 neu
const float MARKEN_KMH[ANZ_MARKEN] = {5, 10, 15, 20, 25};

enum Zustand : uint8_t { BEREIT, SCHARF, LAEUFT };

// Dauer in µs für FENSTER Impulse bei kmh
inline uint32_t schwelleDt(float kmh) {
  return (uint32_t)(FENSTER * UMFANG_M / PPR / (kmh / 3.6) * 1e6 + 0.5);
}

struct Messung {
  volatile Zustand zustand = BEREIT;
  volatile uint32_t t0 = 0, letzterPuls = 0, fensterStart = 0, zaehler = 0;
  volatile uint32_t markeUs[ANZ_MARKEN] = {0};  // 0 = nicht erreicht, sonst µs ab t0
  volatile uint32_t minDt = UINT32_MAX, maxUs = 0;
  volatile uint32_t vorDt = 0, vorMitte = 0;     // letztes Fenster, für die Interpolation
  uint32_t schwelle[ANZ_MARKEN];                // im RAM, damit die ISR sie lesen darf

  Messung() { for (int k = 0; k < ANZ_MARKEN; k++) schwelle[k] = schwelleDt(MARKEN_KMH[k]); }

  void scharfSchalten() {
    zustand = BEREIT;  // ISR ignoriert Impulse, solange wir nullen
    t0 = 0; letzterPuls = 0; fensterStart = 0; zaehler = 0;
    for (int k = 0; k < ANZ_MARKEN; k++) markeUs[k] = 0;
    minDt = UINT32_MAX; maxUs = 0; vorDt = 0; vorMitte = 0;
    zustand = SCHARF;
  }

  void puls(uint32_t jetzt);  // in messung.cpp, liegt im IRAM

  float maxKmh() const {
    return minDt == UINT32_MAX ? 0 : FENSTER * UMFANG_M / PPR / (minDt * 1e-6) * 3.6;
  }
};

// Text als JSON-String: escapen, Steuerzeichen raus, max. 32 Byte ohne UTF-8-Zeichen zu zerschneiden
inline String jsonText(const String& s) {
  unsigned int ende = s.length() > 32 ? 32 : s.length();
  while (ende > 0 && ende < s.length() && ((uint8_t)s[ende] & 0xC0) == 0x80) ende--;  // nicht mitten im Umlaut kürzen
  String t = s.substring(0, ende);
  String r = "\"";
  for (char c : t) {
    if ((uint8_t)c < 0x20) continue;
    if (c == '"' || c == '\\') r += '\\';
    r += c;
  }
  return r + "\"";
}
