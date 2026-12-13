# Pruebas

## En el PC (sin XDK) — lo ejecuta la CI en cada push
| Prueba | Comando | Qué cubre |
|---|---|---|
| Manifiesto v2 | `make -C tools/hosttest manifest` | Casos válidos e inválidos, límites, UTF-8 y 200 000 entradas aleatorias (ASan/UBSan) |
| Firma | `make -C tools/hosttest signature` | Firma de `sign_release.py` verificada con BearSSL, igual que la consola, y control negativo |
| CHANGELOG | `python tools/changelog.py check` | Formato, secciones y caracteres dibujables |
| Catálogo | `python tools/devices.py check` | Esquema y reglas de evidencia |
| Parser HID | `tools/hosttest/run.ps1` (Windows + VS) | Parsers de mandos de `src/bt360_hid_parse.c` |
| Vista previa | `sh tools/preview/build.sh` | Diseño de la pantalla Novedades (PNG) |

## En la consola (manual, con XBDM/FTP)
El protocolo del autor original está en `docs/PRUEBAS.md`: tú haces la acción y se revisa el log (`tools\xbdm.ps1 log`).

### Actualizaciones (nuevo)
| # | Prueba | Resultado esperado |
|---|---|---|
| U1 | Instalar a mano la build con tu clave y abrir el Manager sin Releases | Sin aviso; en el log, "update2" falla en silencio y el v1 también |
| U2 | Publicar beta 3.5.0, con el canal beta desactivado | No avisa (los pre-releases no son `latest`) |
| U3 | Activar el canal beta (◄/►) y pulsar Buscar | Aparece Novedades con canal Beta |
| U4 | B (Más tarde), cerrar y abrir el Manager | Vuelve a avisar |
| U5 | Y (Omitir) y abrir de nuevo | No avisa de 3.5.0 |
| U6 | A (Actualizar) | Descarga, verifica y pide reiniciar |
| U7 | Reiniciar | "Lo nuevo en esta versión" una vez; la segunda apertura ya no lo muestra |
| U8 | Cortar la luz durante la instalación (con cuidado; solo si aceptas el riesgo) | Al abrir, aviso de reparación y la versión anterior funciona |
| U9 | Probar en 480p y 720p | Nada recortado por la zona segura; texto legible |
| U10 | Manifiesto manipulado (otro `update2.txt` sin firmar) | Se rechaza: "update2: firma invalida" en `Hdd1:\blue360_update.log` |

### Objetivos de estabilidad (iniciales, no garantizados)
- 50 arranques sin congelamientos atribuibles al plugin.
- 100 ciclos de conexión y desconexión por mando compatible.
- Sesiones de 4 h sin errores críticos ni crecimiento de memoria.
