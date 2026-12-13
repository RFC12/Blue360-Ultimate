"""Genera una clave de PRUEBA, firma un update.txt y un update2.txt como lo hace tools/sign_release.py y deja la
clave publica en <out>/update_pubkey.h para que test_signature.c la verifique con BearSSL. No toca manager/."""
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import changelog  # noqa: E402
import sign_release  # noqa: E402
from cryptography.hazmat.primitives import serialization  # noqa: E402
from cryptography.hazmat.primitives.asymmetric import ec  # noqa: E402

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
key = ec.generate_private_key(ec.SECP256R1())
q = key.public_key().public_bytes(serialization.Encoding.X962, serialization.PublicFormat.UncompressedPoint)
(out / "update_pubkey.h").write_text(
    "static const unsigned char g_updPubKey[65] = {" + ", ".join(f"0x{b:02X}" for b in q) + "};\n", encoding="utf-8")
versions, _ = changelog.parse()
v = versions[0]["version"]
plugin, manager = os.urandom(1000), os.urandom(2000)
man2, _ = changelog.build_manifest(v, [("plugin", plugin), ("manager", manager)], versions)
man1 = f"version={v}\nplugin 1000 0\nmanager 2000 0\nnotes=prueba\n".encode()
for name, data in (("update2", man2), ("update", man1)):
    (out / f"{name}.txt").write_bytes(data)
    (out / f"{name}.sig").write_bytes(sign_release.sign_raw(key, data))
print(f"Firmados update.txt y update2.txt (v{v}) con una clave de prueba en {out}")
