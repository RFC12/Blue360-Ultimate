# Errores conocidos

Fuente detallada: `docs/PRUEBAS.md` (logs del autor original) y `research/seed/experiments_bugs.json`.

| ID | Error | Gravedad | Estado | Cómo evitarlo |
|---|---|---|---|---|
| H1 | Congela al sacar el adaptador con un mando **activo** | Crítica | Abierto · hipótesis K-0008 · rama `fix/h1-envio-diferido` | Apaga los mandos antes de sacar el adaptador |
| H1 (aparcado) | Congela al sacar el adaptador con un slot aparcado | — | ✅ Resuelto (contexto de clase 6) | — |
| H2 | Congela al enchufar un mando USB con un BT ligado | Alta | Protegido: el USB no se toma. Causa abierta | Conecta los mandos USB antes que los Bluetooth |
| CSR-1LE | El CSR8510 solo admite 1 enlace BLE | Media | Limitación del adaptador | Un mando BLE a la vez con ese adaptador |
| BLE-HOLD | Mando BLE genérico: mantener un botón cuenta como una pulsación | Media | Arreglo subido sin probar | — |

Para reportar uno: Opciones → Ayuda → Reporte en la consola, o un *issue* con `Hdd1:\bt360_*.log`.
