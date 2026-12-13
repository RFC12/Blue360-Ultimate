# Investigación

- **Base de conocimiento:** `research/` (SQLite + FTS5). Ver `research/README.md`.
- **Hallazgos con logs del autor original:** `docs/PRUEBAS.md`.
- **Guía Xbox (17559):** `docs/GUIA_INVESTIGACION.md`.
- **Herramientas de ingeniería inversa incluidas:** `tools/xbdm_dump.py` (volcar xboxkrnl/xam por XBDM), `tools/ppcdis.py` (desensamblador PowerPC), `tools/xbdm_listen.py` (espejo de log en vivo).

## Fuentes externas de referencia (prompt maestro §5)
Antes de copiar código de cualquiera de estas fuentes, comprueba su licencia y regístrala en `research/seed/dependencies.json`:
- BTstack;
- BlueRetro;
- Xenia;
- Free60;
- UsbdSecPatch;
- hiddriver360;
- usb-audio-x360;
- SDL (`gamecontrollerdb` para mapeos HID).

## Niveles de evidencia
1. Confirmada en hardware real
2. Confirmada mediante análisis de código
3. Confirmada mediante pruebas automatizadas
4. Hipótesis técnica
5. Información pendiente de verificar
6. Información descartada
