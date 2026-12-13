# ADR 0001 — Origen de actualizaciones y manifiesto v2

**Estado:** aceptada (13 dic 2026)

**Contexto:** el actualizador original descargaba `update.txt` (una línea de notas de 512 bytes) del repo de sebastian09781. Se quiere que la consola detecte lo que publique RFC12 y muestre novedades ricas.

**Decisión:**
- El repo se define en un solo sitio (`manager/blue360_repo.h`).
- Se añade un **manifiesto v2 separado** (`update2.txt` + `.sig`, hasta 16 KB) en vez de ampliar el v1, para no superar el búfer de 4 KB de las instalaciones antiguas.
- Formato de líneas `clave=valor`, no JSON: un analizador de unas 300 líneas, sin memoria dinámica y fácil de someter a fuzzing.
- El CHANGELOG es la única fuente de las notas.
- Canal beta mediante un Release rodante `canal-beta`. GitHub excluye los pre-releases de `latest`, así que el canal estable no se ve afectado.

**Consecuencias:**
- Cada Release lleva v1 y v2.
- La clave de firma es nueva: las instalaciones del Blue360 original no migran solas.
