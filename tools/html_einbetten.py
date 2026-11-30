# Packt RC_Pruefstand_ESP32/index.html gzip-komprimiert in webseite.h, damit die Seite in der Firmware steckt.
# Nach jeder Änderung an index.html ausführen:  python tools/html_einbetten.py
# Als Byte-Array statt Klartext: kleiner, und Upload-Portale stören sich nicht an HTML/JS im Quelltext.
import gzip
from pathlib import Path

ordner = Path(__file__).resolve().parent.parent / "RC_Pruefstand_ESP32"
html = (ordner / "index.html").read_bytes()
gz = gzip.compress(html, compresslevel=9, mtime=0)
assert gzip.decompress(gz) == html
zeilen = ",\n".join(",".join(f"0x{b:02x}" for b in gz[i:i + 24]) for i in range(0, len(gz), 24))
(ordner / "webseite.h").write_text(
    "// Automatisch erzeugt aus index.html mit tools/html_einbetten.py – nicht von Hand ändern.\n"
    "// Die Weboberfläche, gzip-komprimiert.\n"
    "#pragma once\n"
    f"const uint8_t WEBSEITE_GZ[] PROGMEM = {{\n{zeilen}\n}};\n",
    encoding="utf-8")
print(f"webseite.h geschrieben ({len(html)} Bytes HTML -> {len(gz)} Bytes gzip)")
