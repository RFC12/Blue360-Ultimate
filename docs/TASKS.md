# Tareas

## Ahora
- [ ] Compilar `main` con el XDK (`/W4 /WX`) y corregir advertencias de MSVC en `ui_whatsnew.c`, `update_manifest.c`, `updater.c` y `main.c`.
- [ ] Generar la clave de firma propia, hacer commit de `manager/update_pubkey.h` y hacer la primera instalación a mano.
- [ ] Publicar una beta de prueba y validar el ciclo completo en la consola (ver `docs/TESTING.md` §Actualizaciones).
- [ ] Probar `fix/h1-envio-diferido` (`docs/AUDITORIA.md` §3.1).

## Actualizaciones
- [ ] Comprobación periódica (cada 6 h configurable) mientras el Manager esté abierto.
- [ ] Mostrar "Canal: Estable/Beta" en la fila de Opciones → Actualizaciones.
- [ ] Insignias "NUEVO" en los apartados indicados por `badge=`.
- [ ] Medir la memoria de BearSSL en el plugin antes de decidir si hay aviso XNotify desde el dashboard.
- [ ] Barra de progreso por componente durante la instalación (hoy es una barra global).

## Estabilidad
- [ ] H1 con mando activo: validar o descartar la hipótesis K-0008.
- [ ] H2: aislar la causa en USBD (0x800D9730 / 0x800D6FA8) con `tools/ppcdis.py`.
- [ ] Limpiar el reseteo de contadores en `OnInterruptComplete` (`hci_transport_xb360.c:499-503`).

## Controles
- [ ] Usar `src/generated/bt360_device_table.h` en `BtHid_DetectPadType`, con una prueba en el PC de equivalencia.
- [ ] Completar las secciones 2 a 3 de `docs/PRUEBAS.md` con DS4, DualSense, Switch Pro y DS3, y actualizar `devices/`.
- [ ] Zonas muertas internas y externas, y curvas por perfil.

## Infraestructura
- [ ] Desplegar un servidor de reportes propio (`server/report-worker`, `wrangler deploy`) y poner su host en `BLUE360_REPORT_HOST` (`manager/blue360_repo.h`). Hasta entonces "Enviar reporte" está desactivado, para no mandar datos al servidor del autor original.
- [ ] Regenerar el atlas (`tools/bake_ui_atlas.py`) si se quiere que el QR de "Acerca de" apunte al fork (hoy apunta al repo original, como crédito).
- [ ] Ampliar `tools/hosttest` para compilar `bt360_hid_parse.c` con gcc (hoy solo con MSVC en `run.ps1`).
- [ ] Búsqueda semántica opcional con Ollama en `research/` (ver `research/README.md`).
