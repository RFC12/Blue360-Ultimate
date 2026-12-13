# ADR 0003 — Correcciones del plugin en ramas `fix/` hasta validarlas en hardware

**Estado:** aceptada (13 dic 2026)

El plugin se ejecuta en modo kernel: un error congela la consola, y ningún emulador reproduce fielmente USBD, XInputd ni los hooks. Por eso:
- Toda corrección de estabilidad va en una rama `fix/<tema>` con su hipótesis, el procedimiento de prueba y el criterio de aceptación en la descripción.
- Se integra en `main` solo con la prueba registrada en `docs/PRUEBAS.md` (logs citados).
- Si falla, la rama y su evidencia se conservan, y se anota como experimento en `research/seed/`.
