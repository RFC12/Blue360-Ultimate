"""Catalogo de perifericos de Blue360 Ultimate (devices/*.json).

    python tools/devices.py check        valida todos los JSON (lo usa la CI)
    python tools/devices.py table        genera src/generated/bt360_device_table.h (tabla compacta para la consola)
    python tools/devices.py matrix       regenera docs/COMPATIBILITY.md
    python tools/devices.py new <id>     crea una plantilla devices/controllers/<id>.json

El PC guarda el catalogo completo en JSON; la consola solo recibe una tabla C pequena (VID, PID, tipo).
Un dispositivo solo pasa a "funciona" con evidencia en hardware real (ver docs/PRUEBAS.md).
Sin dependencias externas.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEV = ROOT / "devices"
EVIDENCE = (
    "Confirmada en hardware real", "Confirmada mediante análisis de código",
    "Confirmada mediante pruebas automatizadas", "Hipótesis técnica",
    "Información pendiente de verificar", "Información descartada",
)
STATUS = ("funciona", "parcial", "por-probar", "no-funciona", "nativo", "desconocido")
PAD_TYPES = ("BT_PAD_GENERIC_HID", "BT_PAD_DS4", "BT_PAD_DUALSENSE", "BT_PAD_SWITCH_PRO", "BT_PAD_DS3", "BT_PAD_XBOX_BLE")
CONNECTIONS = ("usb", "bt-classic", "ble", "rf-nativo", "2.4ghz")
HEX4 = re.compile(r"^([0-9A-F]{4}|\*)$")

COMMON = {"schema": int, "id": str, "name": str, "vid": str, "pids": list, "status": str, "evidence": str,
          "verified": list, "known_issues": list}
CONTROLLER = dict(COMMON, vendor=str, connection=list, parser=str)
ADAPTER = dict(COMMON, chipset=str, bt_version=str, usb_class=str, profiles=list)


def load(kind):
    out = []
    for p in sorted((DEV / kind).glob("*.json")):
        out.append((p, json.loads(p.read_text(encoding="utf-8"))))
    return out


def validate(path, d, spec):
    errs = []
    for k, t in spec.items():
        if k not in d:
            errs.append(f"falta '{k}'")
        elif not isinstance(d[k], t):
            errs.append(f"'{k}' debe ser {t.__name__}")
    if errs:
        return [f"{path.name}: {e}" for e in errs]
    if d["schema"] != 1:
        errs.append("schema debe ser 1")
    if d["id"] != path.stem:
        errs.append(f"id '{d['id']}' no coincide con el nombre del archivo")
    if not HEX4.match(d["vid"]):
        errs.append("vid debe ser 4 hex en mayusculas o *")
    if not d["pids"] or any(not HEX4.match(p) for p in d["pids"]):
        errs.append("pids debe tener 4 hex en mayusculas o *")
    if d["status"] not in STATUS:
        errs.append(f"status debe ser uno de {STATUS}")
    if d["evidence"] not in EVIDENCE:
        errs.append(f"evidence debe ser uno de {EVIDENCE}")
    if d["status"] == "funciona" and d["evidence"] != "Confirmada en hardware real":
        errs.append("'funciona' exige evidencia 'Confirmada en hardware real'")
    if d["evidence"] == "Confirmada en hardware real" and not d["verified"]:
        errs.append("la evidencia en hardware necesita al menos una referencia en 'verified'")
    if "pad_type" in d and d["pad_type"] is not None and d["pad_type"] not in PAD_TYPES:
        errs.append(f"pad_type debe ser uno de {PAD_TYPES} o null")
    for c in d.get("connection", []):
        if c not in CONNECTIONS:
            errs.append(f"conexion desconocida '{c}'")
    return [f"{path.name}: {e}" for e in errs]


def check():
    errs, ids = [], set()
    for kind, spec in (("controllers", CONTROLLER), ("adapters", ADAPTER)):
        for p, d in load(kind):
            errs += validate(p, d, spec)
            if d.get("id") in ids:
                errs.append(f"{p.name}: id duplicado")
            ids.add(d.get("id"))
    for e in errs:
        print("ERROR:", e)
    print(f"Catalogo: {len(ids)} dispositivos, {len(errs)} errores")
    return 0 if not errs else 1


def table():
    rows = []
    for _, d in load("controllers"):
        if d.get("pad_type") is None or d["vid"] == "*":
            continue
        for pid in d["pids"]:
            rows.append((d["vid"], pid, d["pad_type"], d["id"]))
    out = ["/* GENERADO por tools/devices.py table a partir de devices/controllers/*.json. No editar a mano. */",
           "#ifndef BT360_DEVICE_TABLE_H", "#define BT360_DEVICE_TABLE_H", "",
           "/* pid 0xFFFF = cualquier PID de ese fabricante */",
           "typedef struct _BT360_DEVICE_ENTRY { unsigned short vid, pid; unsigned char padType; } BT360_DEVICE_ENTRY;", "",
           "static const BT360_DEVICE_ENTRY g_bt360DeviceTable[] = {"]
    for vid, pid, pt, did in rows:
        p = "0xFFFFu" if pid == "*" else f"0x{pid}u"
        out.append(f"    {{ 0x{vid}u, {p}, (unsigned char){pt} }}, /* {did} */")
    out += ["};", "", "#endif /* BT360_DEVICE_TABLE_H */", ""]
    dst = ROOT / "src" / "generated" / "bt360_device_table.h"
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text("\n".join(out), encoding="utf-8")
    print(f"Escrito {dst.relative_to(ROOT)} ({len(rows)} entradas)")
    return 0


ICON = {"funciona": "✅ Funciona", "parcial": "⚠️ Parcial", "por-probar": "🧪 Por probar en hardware",
        "no-funciona": "❌ No funciona", "nativo": "🎮 Nativo de la consola", "desconocido": "❔ Desconocido"}


def matrix():
    md = ["# Compatibilidad", "",
          "Generado por `python tools/devices.py matrix` desde `devices/`. **No edites esta tabla a mano**: cambia el JSON.",
          "", "Un dispositivo solo figura como «Funciona» si hay una prueba en hardware real registrada "
          "(normalmente en `docs/PRUEBAS.md`). «Por probar» significa que el código lo contempla, pero nadie lo ha verificado.",
          "", "## Mandos", "", "| Mando | VID:PID | Conexión | Estado | Evidencia | Problemas conocidos |", "|---|---|---|---|---|---|"]
    for _, d in load("controllers"):
        ids = ", ".join(f"{d['vid']}:{p}" for p in d["pids"])
        md.append(f"| {d['name']} | {ids} | {', '.join(d['connection'])} | {ICON[d['status']]} | "
                  f"{'; '.join(d['verified']) or d['evidence']} | {'; '.join(d['known_issues']) or '-'} |")
    md += ["", "## Adaptadores Bluetooth", "", "| Adaptador | Chip | VID:PID | Bluetooth | Estado | Evidencia | Problemas conocidos |",
           "|---|---|---|---|---|---|---|"]
    for _, d in load("adapters"):
        ids = ", ".join(f"{d['vid']}:{p}" for p in d["pids"])
        md.append(f"| {d['name']} | {d['chipset']} | {ids} | {d['bt_version']} | {ICON[d['status']]} | "
                  f"{'; '.join(d['verified']) or d['evidence']} | {'; '.join(d['known_issues']) or '-'} |")
    md += ["", "## Cómo añadir un dispositivo", "",
           "1. `python tools/devices.py new mi-mando` y rellena el JSON.",
           "2. Si lo probaste en la consola, anota la prueba en `docs/PRUEBAS.md` y cita la línea en `verified`.",
           "3. `python tools/devices.py check && python tools/devices.py matrix && python tools/devices.py table`.", ""]
    (ROOT / "docs" / "COMPATIBILITY.md").write_text("\n".join(md), encoding="utf-8")
    print("Escrito docs/COMPATIBILITY.md")
    return 0


def new(did):
    p = DEV / "controllers" / f"{did}.json"
    if p.exists():
        sys.exit(f"Ya existe {p}")
    p.write_text(json.dumps({
        "schema": 1, "id": did, "name": "", "vendor": "", "vid": "0000", "pids": ["0000"], "connection": ["usb"],
        "pad_type": "BT_PAD_GENERIC_HID", "parser": "Parser genérico por descriptor HID", "pairing": None,
        "reconnect": None, "rumble": None, "led": None, "battery": None, "status": "por-probar",
        "evidence": "Información pendiente de verificar", "verified": [], "known_issues": []},
        ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Creado {p.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    cmds = {"check": check, "table": table, "matrix": matrix}
    if a and a[0] in cmds:
        sys.exit(cmds[a[0]]())
    if len(a) == 2 and a[0] == "new":
        sys.exit(new(a[1]))
    print(__doc__)
    sys.exit(2)
