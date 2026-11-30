/*
 RC Rollenprüfstand – ESP32-S3 mit Weboberfläche

 Board:   ESP32S3 Dev Module (Arduino-ESP32 Core 3.x)
 WLAN:    eigener Access Point "RC-Pruefstand", Seite unter http://192.168.4.1

 Encoder: E38S6G5-600B-G24N, 600 PPR, NPN Open Collector
          Versorgung 5 V, GND gemeinsam mit dem ESP32
          Kanal A (oder B) -> GPIO 4, Pullup 2,2–4,7 kΩ nach 3,3 V (NIE nach 5 V!)
 Rolle:   60 mm Durchmesser
*/

#define SELBSTTEST 0   // 1 = beim Start Messlogik prüfen, Ergebnis im Serial Monitor

#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include "messung.h"
#include "webseite.h"
#if SELBSTTEST
#include "selbsttest.h"
#endif

#define ENCODER_PIN 4
#define AP_SSID "RC-Pruefstand"
#define AP_PASS "pruefstand"            // mindestens 8 Zeichen

// Lauf-Ende nach so langer Inaktivität
#define MAX_RESET_ZEIT_MS 10000UL
// Mindestanzahl Impulse pro 100 ms, damit es als "Aktivität" zählt (filtert Encoder-Zittern)
#define AKTIVITAETS_SCHWELLE 10
#define MAX_LAEUFE 50
#define DATEI "/laeufe.txt"

WebServer server(80);
Messung messung;

volatile uint32_t impulse = 0;
uint32_t letzteImpulse = 0, letzteMessung = 0, letzteAktivitaet = 0;
uint32_t wegImpulse = 0;  // Impulse seit Start, bleibt nach dem Laufende stehen

float speedKmh = 0, rpm = 0, maxSpeed = 0, maxRpm = 0;

// Angaben zum aktuellen Lauf (vom Start-Button)
String lAuto, lFahrer;
float lUe = 0, lRad = 0, lVolt = 0;

// ----------------------
// Encoder Interrupt
// ----------------------
void IRAM_ATTR encoderISR() {
  impulse = impulse + 1;
  messung.puls(micros());
}

// ----------------------
// Live-Werte, alle 100 ms
// ----------------------
void berechneWerte(uint32_t dtMs) {
  uint32_t jetzt = impulse;
  uint32_t imp = jetzt - letzteImpulse;  // Differenz statt Nullsetzen: kein Wettlauf mit der ISR
  letzteImpulse = jetzt;

  if (imp > AKTIVITAETS_SCHWELLE) letzteAktivitaet = millis();
  if (messung.zustand != BEREIT) wegImpulse += imp;

  float umdrehungen = (float)imp / PPR;
  rpm = umdrehungen * 60000.0f / dtMs;
  speedKmh = umdrehungen * UMFANG_M / (dtMs / 1000.0f) * 3.6f;

  if (speedKmh > maxSpeed) maxSpeed = speedKmh;
  if (rpm > maxRpm) maxRpm = rpm;
}

// ----------------------
// JSON-Hilfen
// ----------------------
String sek(uint32_t us) { return us ? String(us / 1e6, 3) : String("null"); }

String markenJson() {
  String s = "[";
  for (int k = 0; k < ANZ_MARKEN; k++) s += sek(messung.markeUs[k]) + ",";
  // 0-max steht erst nach dem Laufende fest
  return s + (messung.zustand == BEREIT ? sek(messung.maxUs) : String("null")) + "]";
}

float zahl(String v) {
  v.replace(',', '.');
  float f = v.toFloat();
  return f > 0 && f < 100000 ? f : 0;
}

// ----------------------
// Läufe speichern (eine JSON-Zeile pro Lauf)
// ----------------------
void speichereLauf() {
  messung.zustand = BEREIT;

  String alt;
  File f = LittleFS.open(DATEI, "r");
  if (f) { alt = f.readString(); f.close(); }

  int nr = 0, anz = 0;
  for (int i = alt.indexOf("{\"nr\":"); i >= 0; i = alt.indexOf("{\"nr\":", i + 1)) nr = max(nr, (int)alt.substring(i + 6).toInt());
  for (char c : alt) if (c == '\n') anz++;

  String zeile = "{\"nr\":" + String(nr + 1) +
                 ",\"auto\":" + jsonText(lAuto) + ",\"fahrer\":" + jsonText(lFahrer) +
                 ",\"ue\":" + String(lUe, 2) + ",\"rad\":" + String(lRad, 1) + ",\"volt\":" + String(lVolt, 2) +
                 ",\"marken\":" + markenJson() + ",\"max\":" + sek(messung.maxUs) +
                 ",\"maxKmh\":" + String(maxSpeed, 1) + ",\"maxRpm\":" + String(maxRpm, 0) + "}\n";
  // abgebrochene letzte Zeile (Stromausfall beim Schreiben) nicht mit der neuen verkleben
  if (alt.length() && !alt.endsWith("\n")) zeile = "\n" + zeile;

  if (anz >= MAX_LAEUFE) {
    while (anz >= MAX_LAEUFE) { alt = alt.substring(alt.indexOf('\n') + 1); anz--; }
    f = LittleFS.open(DATEI, "w");
    if (f) { f.print(alt); f.print(zeile); f.close(); }
  } else {
    f = LittleFS.open(DATEI, "a");
    if (f) { f.print(zeile); f.close(); }
  }
  if (!f) Serial.println("Fehler: Lauf konnte nicht gespeichert werden");
  Serial.print("Lauf gespeichert: "); Serial.print(zeile);
}

// ----------------------
// HTTP
// ----------------------
const char* ZUSTAND_TXT[] = {"bereit", "scharf", "laeuft"};

void handleLive() {
  String s = "{\"state\":\"" + String(ZUSTAND_TXT[messung.zustand]) + "\"" +
             ",\"rpm\":" + String(rpm, 0) + ",\"kmh\":" + String(speedKmh, 1) +
             ",\"mph\":" + String(speedKmh / 1.609344f, 1) +
             ",\"maxKmh\":" + String(maxSpeed, 1) + ",\"maxRpm\":" + String(maxRpm, 0) +
             ",\"weg\":" + String(wegImpulse * UMFANG_M / PPR, 2) +
             ",\"marken\":" + markenJson() + "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

void handleStart() {
  lAuto = server.arg("auto");
  lFahrer = server.arg("fahrer");
  lUe = zahl(server.arg("ue"));
  lRad = zahl(server.arg("rad"));
  lVolt = zahl(server.arg("volt"));
  messung.scharfSchalten();
  maxSpeed = 0; maxRpm = 0; wegImpulse = 0;
  letzteAktivitaet = millis();
  server.send(200, "text/plain", "ok");
}

void handleReset() {
  LittleFS.remove(DATEI);
  messung.scharfSchalten();
  messung.zustand = BEREIT;
  maxSpeed = 0; maxRpm = 0; wegImpulse = 0;
  server.send(200, "text/plain", "ok");
}

void handleRuns() {
  server.sendHeader("Cache-Control", "no-store");
  File f = LittleFS.open(DATEI, "r");
  if (!f) { server.send(200, "text/plain", ""); return; }
  server.streamFile(f, "text/plain");
  f.close();
}

// ----------------------
// Setup
// ----------------------
void setup() {
  Serial.begin(115200);
#if SELBSTTEST
  selbsttest();
#endif

  pinMode(ENCODER_PIN, INPUT);  // externer Pullup nach 3,3 V, der interne ist zu schwach
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN), encoderISR, FALLING);

  if (!LittleFS.begin(true)) Serial.println("Fehler: LittleFS nicht verfügbar");

  WiFi.softAP(AP_SSID, AP_PASS);

  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, "text/html", (const char*)WEBSEITE_GZ, sizeof(WEBSEITE_GZ));
  });
  server.on("/live", HTTP_GET, handleLive);
  server.on("/runs", HTTP_GET, handleRuns);
  server.on("/start", HTTP_POST, handleStart);
  server.on("/reset", HTTP_POST, handleReset);
  server.begin();

  Serial.print("RC Pruefstand gestartet: http://");
  Serial.println(WiFi.softAPIP());
}

// ----------------------
// Loop
// ----------------------
void loop() {
  server.handleClient();

  uint32_t jetzt = millis();
  if (jetzt - letzteMessung >= 100) {
    berechneWerte(jetzt - letzteMessung);
    letzteMessung = jetzt;

    if (messung.zustand == LAEUFT && millis() - letzteAktivitaet >= MAX_RESET_ZEIT_MS) speichereLauf();
  }
}
