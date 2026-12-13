# ADR 0002 — Catálogo de dispositivos en JSON, tabla C en la consola

**Estado:** aceptada (13 dic 2026)

**Decisión:**
- El catálogo completo (nombres, evidencias, problemas) vive en `devices/*.json` en el PC.
- `tools/devices.py table` genera una tabla C mínima (VID, PID, tipo) para la consola. La consola no carga JSON ni bases de datos.
- Un dispositivo solo pasa a "funciona" con evidencia en hardware real; la validación lo impone.

**Pendiente:** sustituir los `if (vid == …)` de `BtHid_DetectPadType` y `bt360_usb_hid.c` por la tabla, con una prueba en el PC que compare los dos resultados antes de cambiarlo.
