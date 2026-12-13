"""Base de conocimiento tecnico de Blue360 Ultimate (SQLite + FTS5). Se ejecuta en el PC, nunca en la consola.

    python research/kb.py build                 recrea research/knowledge.db desde research/seed/*.json y la documentacion
    python research/kb.py search "XInputd clase 6"
    python research/kb.py show K-0003
    python research/kb.py add                   alta interactiva (escribe en research/seed/local.json)
    python research/kb.py stats

Lo que se versiona en git son los JSON de research/seed/: legibles, revisables en un PR y reproducibles.
knowledge.db es un derivado (esta en .gitignore) y se regenera con "build".

Cada registro lleva el nivel de evidencia del prompt maestro; una hipotesis nunca se guarda como hecho.
Busqueda semantica opcional con Ollama: ver research/README.md.
"""
import json
import re
import sqlite3
import sys
from datetime import date
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
DB = HERE / "knowledge.db"
SEED = HERE / "seed"

EVIDENCE = (
    "Confirmada en hardware real", "Confirmada mediante análisis de código",
    "Confirmada mediante pruebas automatizadas", "Hipótesis técnica",
    "Información pendiente de verificar", "Información descartada",
)

SCHEMA = """
CREATE TABLE knowledge (
    id TEXT PRIMARY KEY, topic TEXT NOT NULL, title TEXT NOT NULL, description TEXT NOT NULL,
    source TEXT, url TEXT, consulted TEXT, ref_version TEXT, files TEXT, evidence TEXT NOT NULL,
    confidence TEXT, verification TEXT, limitations TEXT, test_results TEXT, tags TEXT
);
CREATE TABLE kernel_ordinals (
    module TEXT NOT NULL, ordinal INTEGER NOT NULL, name TEXT NOT NULL, signature TEXT,
    used_in TEXT, evidence TEXT NOT NULL, notes TEXT, PRIMARY KEY (module, ordinal)
);
CREATE TABLE experiments (
    id TEXT PRIMARY KEY, date TEXT, bug TEXT, hypothesis TEXT, setup TEXT, result TEXT,
    conclusion TEXT, logs TEXT, evidence TEXT NOT NULL
);
CREATE TABLE bugs (
    id TEXT PRIMARY KEY, title TEXT, status TEXT, severity TEXT, summary TEXT, root_cause TEXT,
    workaround TEXT, fix TEXT, evidence TEXT NOT NULL
);
CREATE TABLE dependencies (
    name TEXT PRIMARY KEY, path TEXT, version TEXT, license TEXT, restrictions TEXT, used_for TEXT
);
CREATE TABLE benchmarks (id INTEGER PRIMARY KEY AUTOINCREMENT, date TEXT, build TEXT, metric TEXT, value REAL, unit TEXT, notes TEXT);
CREATE TABLE builds (id INTEGER PRIMARY KEY AUTOINCREMENT, date TEXT, commit_sha TEXT, target TEXT, result TEXT, notes TEXT);
CREATE TABLE docs (path TEXT PRIMARY KEY, title TEXT, body TEXT);
CREATE VIRTUAL TABLE fts USING fts5(kind, ref, title, body, tokenize = 'unicode61 remove_diacritics 2');
"""


def seeds():
    for p in sorted(SEED.glob("*.json")):
        yield p, json.loads(p.read_text(encoding="utf-8"))


def check_evidence(where, value):
    if value not in EVIDENCE:
        raise SystemExit(f"{where}: evidencia invalida '{value}'. Usa una de: {', '.join(EVIDENCE)}")


def build():
    if DB.exists():
        DB.unlink()
    con = sqlite3.connect(DB)
    con.executescript(SCHEMA)
    n = {"knowledge": 0, "kernel_ordinals": 0, "experiments": 0, "bugs": 0, "dependencies": 0, "docs": 0}
    for path, data in seeds():
        for k in data.get("knowledge", []):
            check_evidence(f"{path.name}:{k['id']}", k["evidence"])
            con.execute("INSERT INTO knowledge VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)", (
                k["id"], k["topic"], k["title"], k["description"], k.get("source"), k.get("url"), k.get("consulted"),
                k.get("ref_version"), ", ".join(k.get("files", [])), k["evidence"], k.get("confidence"),
                k.get("verification"), k.get("limitations"), k.get("test_results"), ", ".join(k.get("tags", []))))
            con.execute("INSERT INTO fts VALUES (?,?,?,?)", ("knowledge", k["id"], k["title"],
                        " ".join(str(k.get(f, "")) for f in ("description", "limitations", "test_results", "tags", "files"))))
            n["knowledge"] += 1
        for o in data.get("kernel_ordinals", []):
            check_evidence(f"{path.name}:{o['module']}#{o['ordinal']}", o["evidence"])
            con.execute("INSERT INTO kernel_ordinals VALUES (?,?,?,?,?,?,?)", (
                o["module"], o["ordinal"], o["name"], o.get("signature"), o.get("used_in"), o["evidence"], o.get("notes")))
            con.execute("INSERT INTO fts VALUES (?,?,?,?)", ("ordinal", f"{o['module']}#{o['ordinal']}", o["name"],
                        f"{o.get('signature', '')} {o.get('used_in', '')} {o.get('notes', '')}"))
            n["kernel_ordinals"] += 1
        for e in data.get("experiments", []):
            check_evidence(f"{path.name}:{e['id']}", e["evidence"])
            con.execute("INSERT INTO experiments VALUES (?,?,?,?,?,?,?,?,?)", (
                e["id"], e.get("date"), e.get("bug"), e.get("hypothesis"), e.get("setup"), e.get("result"),
                e.get("conclusion"), e.get("logs"), e["evidence"]))
            con.execute("INSERT INTO fts VALUES (?,?,?,?)", ("experiment", e["id"], e.get("hypothesis", ""),
                        f"{e.get('setup', '')} {e.get('result', '')} {e.get('conclusion', '')}"))
            n["experiments"] += 1
        for b in data.get("bugs", []):
            check_evidence(f"{path.name}:{b['id']}", b["evidence"])
            con.execute("INSERT INTO bugs VALUES (?,?,?,?,?,?,?,?,?)", (
                b["id"], b["title"], b["status"], b.get("severity"), b.get("summary"), b.get("root_cause"),
                b.get("workaround"), b.get("fix"), b["evidence"]))
            con.execute("INSERT INTO fts VALUES (?,?,?,?)", ("bug", b["id"], b["title"],
                        f"{b.get('summary', '')} {b.get('root_cause', '')} {b.get('workaround', '')}"))
            n["bugs"] += 1
        for d in data.get("dependencies", []):
            con.execute("INSERT INTO dependencies VALUES (?,?,?,?,?,?)", (
                d["name"], d.get("path"), d.get("version"), d.get("license"), d.get("restrictions"), d.get("used_for")))
            n["dependencies"] += 1
    # Documentacion del repositorio, troceada por seccion "## "
    for md in sorted(list(ROOT.glob("*.md")) + list((ROOT / "docs").rglob("*.md"))):
        text = md.read_text(encoding="utf-8", errors="replace")
        rel = md.relative_to(ROOT).as_posix()
        con.execute("INSERT INTO docs VALUES (?,?,?)", (rel, md.stem, text))
        for i, part in enumerate(re.split(r"\n(?=## )", text)):
            title = part.strip().splitlines()[0].lstrip("# ").strip() if part.strip() else rel
            con.execute("INSERT INTO fts VALUES (?,?,?,?)", ("doc", f"{rel}#{i}", title, part))
        n["docs"] += 1
    con.commit()
    con.close()
    print("knowledge.db: " + ", ".join(f"{k}={v}" for k, v in n.items()))


def connect():
    if not DB.exists():
        build()
    return sqlite3.connect(DB)


def search(q, limit=12):
    con = connect()
    terms = " ".join(f'"{t}"' for t in re.findall(r"\w+", q, re.UNICODE))
    rows = con.execute("SELECT kind, ref, title, snippet(fts, 3, '[', ']', ' ... ', 18) FROM fts WHERE fts MATCH ? "
                       "ORDER BY rank LIMIT ?", (terms, limit)).fetchall()
    if not rows:
        print("Sin resultados.")
    for kind, ref, title, snip in rows:
        print(f"[{kind}] {ref} - {title}\n    {snip.replace(chr(10), ' ')}\n")


def show(ref):
    con = connect()
    con.row_factory = sqlite3.Row
    for table, key in (("knowledge", "id"), ("experiments", "id"), ("bugs", "id")):
        r = con.execute(f"SELECT * FROM {table} WHERE {key} = ?", (ref,)).fetchone()
        if r:
            for k in r.keys():
                if r[k]:
                    print(f"{k:>13}: {r[k]}")
            return
    print("No encontrado.")


def stats():
    con = connect()
    for t in ("knowledge", "kernel_ordinals", "experiments", "bugs", "dependencies", "docs"):
        print(f"{t:>16}: {con.execute(f'SELECT COUNT(*) FROM {t}').fetchone()[0]}")
    print("\nConocimiento por nivel de evidencia:")
    for ev, c in con.execute("SELECT evidence, COUNT(*) FROM knowledge GROUP BY evidence ORDER BY 2 DESC"):
        print(f"  {c:>3}  {ev}")


def add():
    path = SEED / "local.json"
    data = json.loads(path.read_text(encoding="utf-8")) if path.exists() else {"knowledge": []}
    existing = [k["id"] for _, d in seeds() for k in d.get("knowledge", [])]
    nid = f"K-{max([int(i[2:]) for i in existing if re.fullmatch(r'K-\d+', i)] + [0]) + 1:04d}"
    print(f"Nuevo registro {nid}")
    rec = {"id": nid, "consulted": date.today().isoformat()}
    for f in ("topic", "title", "description", "source", "url", "ref_version", "limitations"):
        rec[f] = input(f"{f}: ").strip()
    rec["files"] = [x.strip() for x in input("archivos (separados por coma): ").split(",") if x.strip()]
    for i, e in enumerate(EVIDENCE):
        print(f"  {i}. {e}")
    rec["evidence"] = EVIDENCE[int(input("evidencia (numero): "))]
    data.setdefault("knowledge", []).append(rec)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Guardado en {path.relative_to(ROOT)}. Ejecuta 'build' para reindexar.")


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        print(__doc__)
    elif a[0] == "build":
        build()
    elif a[0] == "search" and len(a) > 1:
        search(" ".join(a[1:]))
    elif a[0] == "show" and len(a) > 1:
        show(a[1])
    elif a[0] == "stats":
        stats()
    elif a[0] == "add":
        add()
    else:
        print(__doc__)
