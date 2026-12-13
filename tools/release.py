"""Publica una version de Blue360 Ultimate en un solo comando.

    python tools/release.py            flujo completo: version -> compilar -> firmar -> revisar -> publicar
    python tools/release.py check      solo comprueba CHANGELOG, version, clave y herramientas (no cambia nada)
    python tools/release.py publish    publica lo que ya esta en build/release/ (pide confirmacion)
    python tools/release.py preview    genera el manifiesto con archivos ficticios y lo valida (sin clave)

Opciones: --skip-build (usa build/bt360.xex y build/bt360_manager.xex ya compilados), --yes (no preguntar;
solo para cuando ya revisaste todo).

Que hace el flujo completo:
 1. Toma la version mas reciente de CHANGELOG.md (la seccion [Sin publicar] no cuenta).
 2. Escribe esa version en manager/updater.h (BLUE360_VERSION).
 3. Compila el plugin y el Manager con build.bat y manager/build_manager.bat (Windows + XDK).
 4. Firma update.txt (v1) y update2.txt (v2) con tu clave (tools/sign_release.py).
 5. Te muestra el resumen y las notas, y pregunta antes de publicar.
 6. Crea el commit "Release vX.Y.Z", el tag y el Release de GitHub con gh. Si la version es beta,
    el Release se marca como pre-release y se actualiza el Release rodante "canal-beta".

La consola NO ve commits ni pushes: solo Releases publicados (ver docs/ACTUALIZACIONES.md).
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import changelog  # noqa: E402

UPDATER_H = ROOT / "manager" / "updater.h"
REPO_H = ROOT / "manager" / "blue360_repo.h"
OUT = ROOT / "build" / "release"
BETA_TAG = "canal-beta"


def say(msg):
    print(f"[release] {msg}")


def run(cmd, **kw):
    say("$ " + " ".join(str(c) for c in cmd))
    return subprocess.run(cmd, cwd=ROOT, check=True, **kw)


def current_version():
    return re.search(r'#define BLUE360_VERSION "([0-9.]+)"', UPDATER_H.read_text(encoding="utf-8")).group(1)


def repo_slug():
    return re.search(r'#define BLUE360_GH_OWNER_REPO "([^"]+)"', REPO_H.read_text(encoding="utf-8")).group(1)


def latest_changelog():
    versions, warnings = changelog.parse()
    if not versions:
        sys.exit("CHANGELOG.md no tiene ninguna version publicable (## [x.y.z] - fecha).")
    return versions[0], warnings


def set_version(v):
    text = UPDATER_H.read_text(encoding="utf-8")
    new = re.sub(r'#define BLUE360_VERSION "[0-9.]+"', f'#define BLUE360_VERSION "{v}"', text)
    if new != text:
        UPDATER_H.write_text(new, encoding="utf-8")
        say(f"manager/updater.h -> {v}")


def ask(question, assume_yes):
    if assume_yes:
        return True
    try:
        return input(f"{question} [s/N] ").strip().lower() in ("s", "si", "sí", "y", "yes")
    except EOFError:
        return False


def check(strict=True):
    ok = True
    entry, warnings = latest_changelog()
    for w in warnings:
        say("AVISO: " + w)
    cur = current_version()
    v = entry["version"]
    say(f"CHANGELOG: v{v} ({entry['channel']}, {entry['date'] or 'sin fecha'}) | instalada en el codigo: v{cur}")
    if changelog._vt(v) < changelog._vt(cur):
        say(f"ERROR: la version del CHANGELOG ({v}) es menor que la del codigo ({cur}).")
        ok = False
    if not entry["date"]:
        say("ERROR: la version no tiene fecha (## [x.y.z] - AAAA-MM-DD).")
        ok = False
    import sign_release
    if not sign_release.KEY.exists():
        say(f"{'ERROR' if strict else 'AVISO'}: no hay clave de firma en {sign_release.KEY} "
            "(python tools/sign_release.py keygen)")
        ok = ok and not strict
    if shutil.which("gh") is None:
        say(f"{'ERROR' if strict else 'AVISO'}: falta GitHub CLI (gh). https://cli.github.com")
        ok = ok and not strict
    say(f"Repositorio de actualizaciones: {repo_slug()}")
    return ok, entry


def build():
    if os.name != "nt":
        sys.exit("Compilar necesita Windows con el XDK de Xbox 360. Usa --skip-build con los .xex ya compilados.")
    run(["cmd", "/c", "build.bat"])
    run(["cmd", "/c", r"manager\build_manager.bat"])


def verify_outputs(v):
    """Comprueba la firma y que el manifiesto v2 se analiza igual que en la consola."""
    import sign_release
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import ec
    from cryptography.hazmat.primitives.asymmetric.utils import encode_dss_signature
    key = serialization.load_pem_private_key(sign_release.KEY.read_bytes(), None)
    for name in ("update.txt", "update2.txt"):
        data = (OUT / name).read_bytes()
        sig = (OUT / name.replace(".txt", ".sig")).read_bytes()
        key.public_key().verify(encode_dss_signature(int.from_bytes(sig[:32], "big"), int.from_bytes(sig[32:], "big")),
                                data, ec.ECDSA(hashes.SHA256()))
    pub = re.findall(r"0x([0-9A-F]{2})", (ROOT / "manager" / "update_pubkey.h").read_text())
    q = key.public_key().public_bytes(serialization.Encoding.X962, serialization.PublicFormat.UncompressedPoint)
    if bytes(int(b, 16) for b in pub) != q:
        sys.exit("ERROR: manager/update_pubkey.h no corresponde a tu clave privada. "
                 "La consola rechazaria esta actualizacion. Ejecuta sign_release.py keygen y recompila.")
    for xex, entry in (("bt360.xex", "plugin"), ("default.xex", "manager")):
        h = hashlib.sha256((OUT / xex).read_bytes()).hexdigest()
        if f"file={entry} " not in (OUT / "update2.txt").read_text(encoding="utf-8") or h not in (OUT / "update2.txt").read_text(encoding="utf-8"):
            sys.exit(f"ERROR: el hash de {xex} no coincide con update2.txt")
    hosttest_parse(OUT / "update2.txt")
    say("Firmas, clave publica y hashes verificados.")


def hosttest_parse(path):
    """Si hay un compilador de C, analiza el manifiesto con el mismo codigo que usa la consola."""
    cc = shutil.which("gcc") or shutil.which("clang")
    if cc is None:
        say("(sin gcc/clang: se omite la prueba del analizador C)")
        return
    exe = ROOT / "build" / "hosttest" / ("test_update_manifest.exe" if os.name == "nt" else "test_update_manifest")
    exe.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run([cc, "-std=c89", "-O1", "-Imanager", "tools/hosttest/test_update_manifest.c",
                    "manager/update_manifest.c", "-o", str(exe)], cwd=ROOT, check=True)
    subprocess.run([str(exe), str(path)], cwd=ROOT, check=True)


def publish(entry, assume_yes):
    v = entry["version"]
    beta = entry["channel"] == "beta"
    files = ["update.txt", "update.sig", "update2.txt", "update2.sig", "bt360.xex", "default.xex", f"Blue360_v{v}.zip"]
    missing = [f for f in files if not (OUT / f).exists()]
    if missing:
        sys.exit(f"Faltan archivos en build/release: {', '.join(missing)}. Ejecuta primero el flujo completo.")
    verify_outputs(v)
    print("\n" + "=" * 70)
    print(f" Blue360 v{v}  |  canal {'BETA (pre-release)' if beta else 'ESTABLE'}  |  repo {repo_slug()}")
    print("=" * 70)
    print((OUT / "NOTAS.md").read_text(encoding="utf-8"))
    for f in files:
        print(f"   {f:28} {(OUT / f).stat().st_size:>10} bytes")
    if not ask(f"\nPublicar v{v} en GitHub ahora? Las consolas lo detectaran al abrir el Manager.", assume_yes):
        say("Cancelado. No se publico nada.")
        return
    draft = subprocess.run(["gh", "release", "view", f"v{v}", "--json", "isDraft", "-q", ".isDraft"], cwd=ROOT,
                           capture_output=True, text=True)
    if draft.returncode == 0 and draft.stdout.strip() == "true":
        run(["gh", "release", "delete", f"v{v}", "--yes"])  # borrador de la CI (release-draft.yml): se reemplaza
    elif draft.returncode == 0:
        sys.exit(f"Ya existe un Release publicado v{v}. Sube la version en CHANGELOG.md.")
    release_files = ["manager/updater.h", "CHANGELOG.md", "manager/update_pubkey.h"]
    changed = subprocess.run(["git", "status", "--porcelain", "--", *release_files], cwd=ROOT,
                             capture_output=True, text=True).stdout
    if changed.strip():  # solo los archivos de la version: nunca "git add -A"
        run(["git", "add", "--", *release_files])
        run(["git", "commit", "-m", f"Release v{v}"])
    tags = subprocess.run(["git", "tag", "-l", f"v{v}"], cwd=ROOT, capture_output=True, text=True).stdout
    if not tags.strip():
        run(["git", "tag", "-a", f"v{v}", "-m", f"Blue360 Ultimate v{v}"])
    run(["git", "push"])
    run(["git", "push", "origin", f"v{v}"])
    cmd = ["gh", "release", "create", f"v{v}", *[str(OUT / f) for f in files],
           "--title", f"Blue360 Ultimate v{v}", "--notes-file", str(OUT / "NOTAS.md"), "--verify-tag"]
    cmd += ["--prerelease"] if beta else ["--latest"]
    run(cmd)
    if beta:
        exists = subprocess.run(["gh", "release", "view", BETA_TAG], cwd=ROOT, capture_output=True).returncode == 0
        if not exists:
            run(["gh", "release", "create", BETA_TAG, "--prerelease", "--title", "Canal beta (automatico)",
                 "--notes", "Release rodante: solo contiene el manifiesto firmado de la ultima beta. "
                            "Las consolas con el canal beta activado lo leen. No lo borres."])
        run(["gh", "release", "upload", BETA_TAG, str(OUT / "update2.txt"), str(OUT / "update2.sig"), "--clobber"])
    say(f"Publicado v{v}. Abre el Manager en la consola para ver la pantalla de novedades.")


def preview():
    entry, warnings = latest_changelog()
    for w in warnings:
        say("AVISO: " + w)
    text, warnings = changelog.build_manifest(entry["version"], [("plugin", b"\0" * 400000), ("manager", b"\0" * 2300000)])
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "update2.preview.txt").write_bytes(text)
    hosttest_parse(OUT / "update2.preview.txt")
    say(f"Vista previa del manifiesto en {OUT / 'update2.preview.txt'}")
    say("Para ver la pantalla: sh tools/preview/build.sh (Linux/WSL/macOS con cairo)")


def main(argv):
    yes = "--yes" in argv
    skip_build = "--skip-build" in argv
    args = [a for a in argv[1:] if not a.startswith("--")]
    cmd = args[0] if args else "all"
    if cmd == "check":
        ok, _ = check()
        return 0 if ok else 1
    if cmd == "preview":
        preview()
        return 0
    if cmd == "publish":
        entry, _ = latest_changelog()
        publish(entry, yes)
        return 0
    if cmd != "all":
        print(__doc__)
        return 2
    ok, entry = check()
    if not ok:
        return 1
    set_version(entry["version"])
    if not skip_build:
        build()
    import sign_release
    for xex in ("bt360.xex", "bt360_manager.xex"):
        p = ROOT / "build" / xex
        if not p.exists():
            sys.exit(f"Falta build/{xex}. Compila primero (o quita --skip-build en Windows).")
        if p.stat().st_mtime < UPDATER_H.stat().st_mtime:
            say(f"AVISO: build/{xex} es anterior al cambio de version: recompila para que lleve v{entry['version']}.")
            if not ask("Seguir de todos modos?", yes):
                return 1
    sign_release.release()
    publish(entry, yes)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except changelog.ChangelogError as e:
        sys.exit(f"ERROR en CHANGELOG.md: {e}")
    except subprocess.CalledProcessError as e:
        sys.exit(f"ERROR: fallo el comando {e.cmd}")
