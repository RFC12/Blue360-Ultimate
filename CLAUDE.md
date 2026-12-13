# Instrucciones permanentes para Claude (y cualquier agente) en Blue360 Ultimate

Lee esto al empezar cada sesión. Después lee `HANDOFF.md` (estado actual) y, si vas a tocar el plugin, `docs/AUDITORIA.md`.

## Qué es este repo
Fork de [Blue360](https://github.com/sebastian09781/Blue360) (MIT, sebastian09781), basado en BT360 (Tupapa2712).
Plugin de DashLaunch para Xbox 360 RGH/JTAG (`src/`, se ejecuta en **modo kernel**) más una app Manager (`manager/`, D3D9).
El objetivo y las reglas completas están en `docs/PROMPT_MAESTRO.md`.

## Reglas que no se rompen
1. **No afirmes que algo funciona porque compila.** Hay seis niveles de evidencia (`research/kb.py`). Solo «Confirmada en hardware real» permite marcar un mando como "funciona" en `devices/`.
2. **Nunca conviertas una hipótesis en un hecho**, ni en el código ni en la documentación.
3. **El plugin corre a DISPATCH_LEVEL en sus callbacks USB.** Nada de esperas, asignaciones grandes ni E/S de archivos en callbacks. No añadas hooks sin verificar firma, ordinal y versión del dashboard.
4. **Cambios de riesgo en el plugin van en una rama `fix/...`** y se integran solo después de probarlos en la consola (`docs/TESTING.md`).
5. **No modifiques NAND, KeyVault, bootloaders ni eFuses.** No publiques material del XDK, claves privadas ni firmware con restricciones.
6. **La clave privada de firma nunca entra al repo.** `manager/update_pubkey.h` (pública) sí.
7. **Publicar un Release pide confirmación del usuario** (`tools/release.py` pregunta). No uses `--yes` en su nombre.
8. Conserva créditos y licencias (`LICENSE.md`, `docs/LICENSES.md`). BTstack es **no comercial**.
9. C del Manager y del plugin: estilo C89 (declaraciones al inicio del bloque) y sin advertencias con `/W4 /WX`.

## Comandos útiles
| Qué | Comando |
|---|---|
| Pruebas en el PC (sin XDK) | `make -C tools/hosttest` (Linux/WSL) o la CI |
| Validar CHANGELOG | `python tools/changelog.py check` |
| Ver la pantalla de novedades en el PC | `sh tools/preview/build.sh` |
| Catálogo de mandos | `python tools/devices.py check && python tools/devices.py matrix` |
| Base de conocimiento | `python research/kb.py build` y luego `python research/kb.py search "..."` |
| Compilar para la consola (Windows + XDK) | `build.bat` y `manager\build_manager.bat` |
| Publicar versión | `python tools/release.py` |
| Logs y capturas de la consola | `tools\xbdm.ps1 log`, `tools\xbdm.ps1 shot` |

## Al terminar una sesión
- Actualiza `HANDOFF.md`: qué cambiaste, qué compila, qué se probó y en qué hardware, y la próxima tarea.
- Si aprendiste algo verificable, añádelo a `research/seed/*.json` con su nivel de evidencia.
- Si cambiaste algo visible para el usuario, añádelo a `## [Sin publicar]` en `CHANGELOG.md`.
