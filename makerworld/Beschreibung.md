# WLAN-Elektronikbox für RC-Rollenprüfstand (ESP32-S3, Handy-Tacho)

**Dieses Modell ist nur das Gehäuse mit Deckel für die Elektronik.** Den Prüfstand selbst (Grundplatte, Rolle, Halter für den Drehgeber, Auto-Halter) enthält es nicht. Auf den Fotos ist die Box an meinem Prüfstand zu sehen.

In die Box passt ein ESP32-S3 auf einem Schraubklemmen-Adapter. Der ESP32 wertet einen Drehgeber an der Prüfstandsrolle aus und baut ein eigenes WLAN auf. Am Handy siehst du im Browser:
- Tacho in km/h und mph
- Drehzahlmesser
- Wegzähler
- Beschleunigungszeiten 0–5, 0–10, 0–15, 0–20, 0–25 km/h und 0–max

Jeder Lauf wird gespeichert, sodass du Autos, Fahrer und Setups vergleichen kannst.

## Enthaltene Dateien
| Datei | Was |
|---|---|
| `RC_Pruefstand_Gehaeuse` | Gehäuse 106 × 77,7 × 27 mm mit 4 Schraubdomen für M2, einem Loch für die USB-C-Buchse M11 und einem 5-mm-Kabelloch |
| `RC_Pruefstand_Deckel_mehrfarbig.3mf` | Steckdeckel mit eingelegter Schrift (WLAN-Name, Passwort, IP), zweifarbig |
| `RC_Pruefstand_Deckel` / `_Schrift` (STL) | derselbe Deckel als zwei STL, zum Beispiel für einfarbigen Druck |

## Nicht enthalten, aber benötigt
- ESP32-S3 DevKit auf dem Schraubklemmen-Adapter MRD076A (84 × 73,5 mm)
- Drehgeber E38S6G5-600B-G24N (600 Impulse pro Umdrehung, NPN), dazu eine Rolle mit 60 mm Ø an deinem Prüfstand
- Widerstand 2,2–4,7 kΩ, USB-C-Einbaubuchse M11, 4 × M2 × 6 Schrauben, 5-V-Netzteil
- Firmware: **https://github.com/RCProjectLab/rc-rollenpruefstand**

## Druck
- **Gehäuse:** ohne Stützen, Boden nach unten, 0,2 mm Schichthöhe, 3 Wände
- **Deckel:** Deckel mit Filament 1, Schrift mit Filament 2, die Außenseite liegt auf der Druckplatte. Ohne AMS druckst du nur die Deckel-STL, einfarbig.
- Die Teile sind mit 0,2 mm Spiel konstruiert. Der Deckel klemmt mit einer Lippe.

## Aufbau
1. Die USB-C-Buchse in das Loch an der Stirnseite schrauben.
2. Die Platine mit 4 × M2 festschrauben.
3. Nach dem Schaltplan verdrahten. Das Kabel des Drehgebers läuft durch das 5-mm-Loch.
   - Drehgeber VCC an 5 V
   - Drehgeber 0 V an GND
   - Kanal A an GPIO 4
   - Widerstand von GPIO 4 nach **3,3 V**, niemals nach 5 V
4. Die Firmware von GitHub mit der Arduino IDE aufspielen:
   - Boardpaket „esp32“ von Espressif, Version 3.x
   - Board „ESP32S3 Dev Module“
5. Den Deckel aufdrücken.

## Bedienung
1. Am Handy das WLAN **RC-Pruefstand** wählen, das Passwort ist **pruefstand**.
2. Im Browser **http://192.168.4.1** öffnen.
3. Auto und Fahrer eintragen, auf **Start** tippen und Gas geben.
4. Steht die Rolle 10 Sekunden still, wird der Lauf gespeichert.
5. **Reset** löscht alle gespeicherten Läufe.
