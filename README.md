# RC-Rollenprüfstand mit ESP32-S3 und Handy-Cockpit

Ein Rollenprüfstand für RC-Autos. Die Daten kommen per WLAN aufs Handy, ein Display brauchst du nicht. Der ESP32 baut ein eigenes WLAN auf. Du verbindest dich damit und siehst im Browser ein Cockpit mit:
- Tacho in km/h und mph
- Drehzahlmesser
- Wegzähler
- Beschleunigungszeiten 0–5, 0–10, 0–15, 0–20, 0–25 km/h und 0–max

Jeder Lauf wird gespeichert, also kannst du Autos, Fahrer und Setups im Diagramm und in der Tabelle vergleichen. Wenn du Übersetzung, Rad-Ø und Akkuspannung einträgst, rechnet die Seite auch die effektive KV des Motors aus.

![Schaltplan](makerworld/Schaltplan.png)

## Teile
- ESP32-S3 DevKit auf einem Schraubklemmen-Adapter (MRD076A ESP32-S3 Terminal Adapter, 84 × 73,5 mm)
- Drehgeber E38S6G5-600B-G24N: 600 Impulse pro Umdrehung, NPN Open Collector
- Prüfstandsrolle mit 60 mm Ø, auf der Welle des Drehgebers
- 1 Widerstand 2,2–4,7 kΩ (Pullup)
- USB-C-Einbaubuchse M11 (etwa 15 mm Einbautiefe) für die 5-V-Versorgung
- 4 Schrauben M2 × 6 für die Platine
- 5-V-Netzteil oder Powerbank

## Druck
- **Gehäuse:** ohne Stützen, Boden nach unten, 0,2 mm Schichthöhe, 3 Wände
- **Deckel:** die 3MF-Datei ist zweifarbig (Deckel = Filament 1, Schrift = Filament 2). Die Schrift liegt bündig in der Oberfläche, auf der Druckplatte liegt die Außenseite. Ohne AMS druckst du die Deckel-STL einfarbig.
- **Toleranz:** insgesamt 0,2 mm für Platine und Deckel. Der Deckel klemmt mit einer Lippe.

## Aufbau
1. Die USB-C-Buchse in das große Loch an der Stirnseite schrauben.
2. Die Platine mit 4 × M2 auf die Dome schrauben.
3. Die Leitungen nach dem Schaltplan anschließen. Das Kabel des Drehgebers kommt durch das 5-mm-Loch an der Längsseite.
   - **Drehgeber:** VCC an 5 V, 0 V an GND, Kanal A an GPIO 4.
   - **Pullup:** Der Widerstand kommt zwischen GPIO 4 und **3,3 V**, niemals an 5 V, sonst geht der ESP32 kaputt. Kanal B und Z bleiben frei.
   - **USB-C-Buchse:** 5 V an 5V, GND an GND.
   - Die Adernfarben deines Drehgebers stehen auf seinem Datenblatt oder Etikett.
4. Den Deckel aufdrücken.

## Firmware aufspielen
1. In der Arduino IDE das Boardpaket **esp32 von Espressif** installieren, Version 3.x.
2. Hier oben auf **Code → Download ZIP** klicken, entpacken und `RC_Pruefstand_ESP32/RC_Pruefstand_ESP32.ino` öffnen.
3. Als Board **ESP32S3 Dev Module** wählen, dazu den passenden COM-Port, dann hochladen.
4. Andere Rollengröße? Dann `ROLLEN_DURCHMESSER_MM` in `messung.h` anpassen.

## Bedienung
1. Den Prüfstand mit 5 V versorgen.
2. Am Handy mit dem WLAN **RC-Pruefstand** verbinden, das Passwort ist **pruefstand**. Beides steht auch auf dem Deckel.
3. Im Browser **http://192.168.4.1** öffnen.
4. Auto, Fahrer und bei Bedarf Übersetzung, Rad-Ø (mm) und Akku (V) eintragen und **Start** drücken.
5. Vollgas geben. Die Messung beginnt mit der ersten Bewegung der Rolle.
6. Steht die Rolle 10 Sekunden still, ist der Lauf vorbei und wird automatisch gespeichert.
7. Unter **Vergleich** stehen alle Läufe. Einzelne Läufe kannst du über die Kästchen ein- und ausblenden.
8. **Reset** löscht alle gespeicherten Läufe. Es bleiben höchstens 50 Läufe gespeichert, ältere fallen raus.

## Tipps
- Das Auto sicher festspannen, damit es nicht von der Rolle springt.
- Durch die Grenze des Drehgebers misst der Prüfstand bis etwa 70 km/h auf der Rolle. Der rote Bereich im Drehzahlmesser zeigt diese Grenze.

## Dateien
| Ordner | Inhalt |
|---|---|
| `RC_Pruefstand_ESP32/` | Arduino-Sketch für den ESP32-S3 |
| `gehaeuse/` | Gehäuse und Deckel als STL/3MF, Fusion-360-Datei |
| `makerworld/` | Schaltplan (PNG/SVG) und Beschreibungstext |
| `tools/` | Hilfsskripte (siehe unten) |

## Weboberfläche ändern
Die Seite steht lesbar in `RC_Pruefstand_ESP32/index.html`. Geflasht wird die gzip-komprimierte Kopie in `webseite.h`.
Nach jeder Änderung an `index.html`:

```
python tools/html_einbetten.py
```

Zum Testen ohne ESP32 spielt `node tools/mock_server.js` den Prüfstand nach (http://127.0.0.1:8081).
