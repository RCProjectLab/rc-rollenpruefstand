# Baut aus Deckel- und Schrift-STL ein mehrfarbiges 3MF (ein Objekt, zwei Teile, Filament 1 und 2).
#   python tools/deckel_3mf.py
# Die Teilzuordnung steht in Metadata/model_settings.config (Bambu Studio / OrcaSlicer).
import struct, zipfile
from pathlib import Path

ordner = Path(__file__).resolve().parent.parent / "gehaeuse"
TEILE = [("Deckel", "RC_Pruefstand_Deckel.stl", "#2B2B2B", 1),
         ("Schrift", "RC_Pruefstand_Deckel_Schrift.stl", "#FFFFFF", 2)]


def lies_stl(pfad):
    d = pfad.read_bytes()
    n = struct.unpack("<I", d[80:84])[0]
    assert len(d) == 84 + 50 * n, f"{pfad.name}: keine gueltige Binaer-STL"
    index, verts, tris = {}, [], []
    for i in range(n):
        f = struct.unpack("<12f", d[84 + 50 * i: 84 + 50 * i + 48])
        t = []
        for k in range(3):
            v = tuple(round(c, 4) for c in f[3 + 3 * k: 6 + 3 * k])
            if v not in index:
                index[v] = len(verts); verts.append(v)
            t.append(index[v])
        if len(set(t)) == 3:
            tris.append(t)
    return verts, tris


def mesh_xml(verts, tris):
    v = "".join(f'<vertex x="{x}" y="{y}" z="{z}"/>' for x, y, z in verts)
    t = "".join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in tris)
    return f"<mesh><vertices>{v}</vertices><triangles>{t}</triangles></mesh>"


meshes = [lies_stl(ordner / datei) for _, datei, _, _ in TEILE]
farben = "".join(f'<base name="{n}" displaycolor="{c}"/>' for n, _, c, _ in TEILE)
objekte = "".join(
    f'<object id="{i + 2}" type="model" pid="1" pindex="{i}" name="{n}">{mesh_xml(*m)}</object>'
    for i, ((n, _, _, _), m) in enumerate(zip(TEILE, meshes)))
gesamt_id = len(TEILE) + 2
komponenten = "".join(f'<component objectid="{i + 2}"/>' for i in range(len(TEILE)))
modell = ('<?xml version="1.0" encoding="UTF-8"?>\n'
          '<model unit="millimeter" xml:lang="de-DE" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">'
          f'<resources><basematerials id="1">{farben}</basematerials>{objekte}'
          f'<object id="{gesamt_id}" type="model" name="RC Pruefstand Deckel"><components>{komponenten}</components></object>'
          f'</resources><build><item objectid="{gesamt_id}"/></build></model>')
teile = "".join(
    f'<part id="{i + 2}" subtype="normal_part"><metadata key="name" value="{n}"/>'
    f'<metadata key="extruder" value="{e}"/></part>' for i, (n, _, _, e) in enumerate(TEILE))
settings = ('<?xml version="1.0" encoding="UTF-8"?>\n<config>'
            f'<object id="{gesamt_id}"><metadata key="name" value="RC Pruefstand Deckel"/>'
            f'<metadata key="extruder" value="1"/>{teile}</object></config>')
types = ('<?xml version="1.0" encoding="UTF-8"?>\n'
         '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
         '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
         '<Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>'
         '<Default Extension="config" ContentType="text/xml"/></Types>')
rels = ('<?xml version="1.0" encoding="UTF-8"?>\n'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Target="/3D/3dmodel.model" Id="rel0" '
        'Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')

ziel = ordner / "RC_Pruefstand_Deckel_mehrfarbig.3mf"
with zipfile.ZipFile(ziel, "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("[Content_Types].xml", types)
    z.writestr("_rels/.rels", rels)
    z.writestr("3D/3dmodel.model", modell)
    z.writestr("Metadata/model_settings.config", settings)

for (n, _, _, e), (v, t) in zip(TEILE, meshes):
    lo = [min(p[k] for p in v) for k in range(3)]; hi = [max(p[k] for p in v) for k in range(3)]
    print(f"{n}: {len(t)} Dreiecke, Filament {e}, {[round(a, 2) for a in lo]} .. {[round(a, 2) for a in hi]}")
print(f"geschrieben: {ziel.name} ({ziel.stat().st_size} Bytes)")
