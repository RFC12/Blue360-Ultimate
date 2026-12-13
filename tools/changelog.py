"""CHANGELOG.md -> manifiesto de actualizacion v2 (update2.txt) de Blue360 Ultimate.

El CHANGELOG es la unica fuente de las novedades que ve la consola. Formato de cada version:

    ## [3.5.0] - 2026-12-13
    canal: beta              (opcional: stable por defecto)
    reinicio: si             (opcional: si por defecto)
    desde: 3.4.0             (opcional: version minima instalada)
    titulo: Novedades visuales y actualizaciones desde tu GitHub
      - en: Visual what's new and updates from your GitHub
    insignias: updates, options

    ### Destacados
    - Pantalla de novedades | Ve que trae cada version antes de instalarla.
      - en: What's new screen | See what each version brings before installing.
    ### Nuevo
    - Canal beta opcional.
      - en: Optional beta channel.
    ### Mejorado / ### Corregido / ### Problemas conocidos
    - ...

Las lineas "  - en:" y "  - pt:" traducen la entrada de arriba. "## [Sin publicar]" se ignora.

Uso:
    python tools/changelog.py manifest 3.5.0 --plugin build/bt360.xex --manager build/bt360_manager.xex
    python tools/changelog.py check            (valida el CHANGELOG; lo usa la CI)
    python tools/changelog.py notes 3.5.0      (texto en Markdown para el Release de GitHub)
"""
import hashlib
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHANGELOG = ROOT / "CHANGELOG.md"

LANGS = ("es", "en", "pt")
SECTIONS = {
    "destacados": "hl", "nuevo": "new", "mejorado": "imp", "corregido": "fix",
    "problemas conocidos": "known",
}
LIMITS = {"hl": 3, "items": 24, "text": 159, "hl_title": 47, "hist": 8}

# Caracteres que la fuente de la consola sabe dibujar (tools/bake_ui_atlas.py)
SUPPORTED = set(chr(c) for c in range(0x20, 0x7F)) | set(
    "áéíóúñÁÉÍÓÚÑüÜ¿¡°•"
    "↔×ãõçâêôàÃÕÇÂÊÔÀ")
REPLACE = {"—": "-", "–": "-", "’": "'", "‘": "'", "“": '"', "”": '"',
           "«": '"', "»": '"', "…": "...", "·": "•", "→": "->", " ": " "}

VERSION_RE = re.compile(r"^## \[(?P<v>[^\]]+)\](?:\s*-\s*(?P<d>\d{4}-\d{2}-\d{2}))?\s*$")


class ChangelogError(Exception):
    pass


def clean(text, where, warnings):
    out = "".join(REPLACE.get(ch, ch) for ch in text.strip())
    out = re.sub(r"\*\*|__|`", "", out)  # sin Markdown en la consola
    bad = sorted(set(ch for ch in out if ch not in SUPPORTED))
    if bad:
        warnings.append(f"{where}: caracteres que la consola no dibuja: {' '.join(repr(c) for c in bad)} (se quitan)")
        out = "".join(ch for ch in out if ch in SUPPORTED)
    return out


def parse(text=None):
    """Devuelve una lista de versiones (la mas reciente primero) y una lista de avisos."""
    text = CHANGELOG.read_text(encoding="utf-8") if text is None else text
    versions, warnings = [], []
    cur = section = last = None
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.rstrip()
        m = VERSION_RE.match(line)
        if m:
            v = m.group("v").strip()
            if v.lower() in ("sin publicar", "unreleased"):
                cur = None
                continue
            if not re.fullmatch(r"\d{1,5}(\.\d{1,5}){0,2}", v):
                raise ChangelogError(f"linea {n}: version invalida '{v}'")
            cur = {"version": v, "date": m.group("d") or "", "channel": "stable", "restart": True,
                   "min_from": "", "title": {}, "badges": [], "hl": [], "items": []}
            versions.append(cur)
            section = last = None
            continue
        if cur is None:
            continue
        if line.startswith("### "):
            name = line[4:].strip().lower()
            if name not in SECTIONS:
                raise ChangelogError(f"linea {n}: seccion desconocida '{line[4:].strip()}' "
                                     f"(usa: {', '.join(s.capitalize() for s in SECTIONS)})")
            section, last = SECTIONS[name], None
            continue
        tr = re.match(r"^\s{2,}-\s*(en|pt|es):\s*(.+)$", line)
        if tr:
            if last is None:
                raise ChangelogError(f"linea {n}: traduccion sin entrada arriba")
            last[tr.group(1)] = tr.group(2)
            continue
        kv = re.match(r"^(canal|reinicio|desde|titulo|insignias):\s*(.*)$", line, re.I)
        if kv and section is None:
            k, val = kv.group(1).lower(), kv.group(2).strip()
            if k == "canal":
                if val not in ("stable", "beta", "estable"):
                    raise ChangelogError(f"linea {n}: canal debe ser estable o beta")
                cur["channel"] = "beta" if val == "beta" else "stable"
            elif k == "reinicio":
                cur["restart"] = val.lower() in ("si", "sí", "yes", "1", "true")
            elif k == "desde":
                cur["min_from"] = val
            elif k == "titulo":
                cur["title"] = {"es": val}
                last = cur["title"]
            elif k == "insignias":
                cur["badges"] = [b.strip() for b in val.split(",") if b.strip()]
            continue
        item = re.match(r"^-\s+(.+)$", line)
        if item and section:
            entry = {"es": item.group(1)}
            if section == "hl":
                cur["hl"].append(entry)
            else:
                entry["cat"] = section
                cur["items"].append(entry)
            last = entry
    for v in versions:
        where = f"[{v['version']}]"
        if len(v["hl"]) > LIMITS["hl"]:
            warnings.append(f"{where}: mas de {LIMITS['hl']} destacados; la consola muestra los primeros")
        if len(v["items"]) > LIMITS["items"]:
            warnings.append(f"{where}: mas de {LIMITS['items']} entradas; la consola muestra las primeras")
    return versions, warnings


def find(versions, version):
    for v in versions:
        if v["version"] == version:
            return v
    raise ChangelogError(f"El CHANGELOG no tiene la version [{version}]")


def _lines_for(entry, key, lang, warnings, where, limit):
    if lang not in entry:
        return []
    return [f"{key}.{lang}={clean(entry[lang], where, warnings)[:limit]}"]


def build_manifest(version, files, versions=None):
    """files: lista de (nombre, bytes). Devuelve (texto_utf8, avisos)."""
    if versions is None:
        versions, warnings = parse()
    else:
        warnings = []
    v = find(versions, version)
    out = ["format=2", f"version={v['version']}", f"channel={v['channel']}"]
    if v["date"]:
        out.append(f"date={v['date']}")
    out.append(f"restart={1 if v['restart'] else 0}")
    if v["min_from"]:
        out.append(f"min_from={v['min_from']}")
    for name, data in files:
        out.append(f"file={name} {len(data)} {hashlib.sha256(data).hexdigest()}")
    w = f"[{version}]"
    for lang in LANGS:
        out += _lines_for(v["title"], "title", lang, warnings, w + " titulo", LIMITS["text"])
        for hl in v["hl"][:LIMITS["hl"]]:
            if lang in hl:
                txt = clean(hl[lang], w + " destacado", warnings)
                title, _, body = txt.partition("|")
                out.append(f"hl.{lang}={title.strip()[:LIMITS['hl_title']]}|{body.strip()[:LIMITS['text']]}")
        for it in v["items"][:LIMITS["items"]]:
            out += _lines_for(it, it["cat"], lang, warnings, w, LIMITS["text"])
    for b in v["badges"][:8]:
        out.append(f"badge={b}")
    older = [o for o in versions if o is not v and _vt(o["version"]) < _vt(v["version"])][:LIMITS["hist"]]
    for o in older:
        summary = o["title"].get("es") or (o["hl"][0]["es"].split("|")[0] if o["hl"] else "")
        if not summary and o["items"]:
            summary = o["items"][0]["es"]
        out.append(f"hist={o['version']}|{o['date']}|{clean(summary, '[' + o['version'] + '] historial', warnings)[:LIMITS['text']]}")
    return ("\n".join(out) + "\n").encode("utf-8"), warnings


def notes_markdown(version):
    versions, _ = parse()
    v = find(versions, version)
    names = {"new": "Nuevo", "imp": "Mejorado", "fix": "Corregido", "known": "Problemas conocidos"}
    md = []
    if v["title"].get("es"):
        md.append(f"**{v['title']['es']}**\n")
    if v["hl"]:
        md.append("### Destacados")
        for hl in v["hl"]:
            t, _, b = hl["es"].partition("|")
            md.append(f"- **{t.strip()}**" + (f" - {b.strip()}" if b.strip() else ""))
    for cat, name in names.items():
        items = [i for i in v["items"] if i["cat"] == cat]
        if items:
            md.append(f"\n### {name}")
            md += [f"- {i['es']}" for i in items]
    md.append("\n---\nBlue360 Ultimate es un fork de [Blue360](https://github.com/sebastian09781/Blue360) "
              "de Juan Sebastian Rodriguez Casas, basado en BT360 de Tupapa2712.")
    return "\n".join(md) + "\n"


def _vt(v):
    return tuple(int(x) for x in (v.split(".") + ["0", "0"])[:3])


def main(argv):
    if len(argv) >= 2 and argv[1] == "check":
        versions, warnings = parse()
        for w in warnings:
            print("AVISO:", w)
        for v in versions:
            build_manifest(v["version"], [("plugin", b"x"), ("manager", b"x")], versions)
        print(f"CHANGELOG OK: {len(versions)} versiones")
        return 0
    if len(argv) >= 3 and argv[1] == "notes":
        sys.stdout.write(notes_markdown(argv[2]))
        return 0
    if len(argv) >= 3 and argv[1] == "manifest":
        files = []
        args = argv[3:]
        for flag, name in (("--plugin", "plugin"), ("--manager", "manager")):
            if flag in args:
                files.append((name, Path(args[args.index(flag) + 1]).read_bytes()))
        if not files:  # vista previa: archivos ficticios
            files = [("plugin", b"\0" * 412345), ("manager", b"\0" * 2345678)]
        text, warnings = build_manifest(argv[2], files)
        for w in warnings:
            print("AVISO:", w, file=sys.stderr)
        sys.stdout.buffer.write(text)
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except ChangelogError as e:
        sys.exit(f"ERROR en CHANGELOG.md: {e}")
