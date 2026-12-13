# HANDOFF — estado del proyecto

_Última actualización: 13 dic 2026 (sesión del port a xsdk)._

## Estado actual
- **Rama `main`:** Blue360 v3.4.0 de sebastian09781, con el historial completo, más el trabajo de Blue360 Ultimate:
  - actualizaciones desde **RFC12/Blue360-Ultimate** con manifiesto v2 firmado;
  - pantalla **Novedades** y "Lo nuevo en esta versión";
  - canal beta, opción de omitir una versión y recuperación de instalaciones cortadas;
  - `tools/release.py` y `tools/changelog.py`;
  - catálogo `devices/`, base de conocimiento `research/`, auditoría `docs/AUDITORIA.md`;
  - CI de GitHub Actions y documentación.
- **Rama `fix/h1-envio-diferido`:** corrección candidata para H1 con mando activo (`docs/AUDITORIA.md` §3.1). **Sin probar en hardware.**

## Decisión (13 dic 2026, tarde): ruta principal = el autor original compila con el XDK
- **Los `.xex` de xsdk no funcionaron en la consola de RFC12** (ni el plugin mínimo de prueba). Ver experimento E-0005.
  Como falla incluso el plugin mínimo, el problema está en el soporte de plugins de xsdk (sin verificar por sus
  autores), no en Blue360. La ruta xsdk queda en pausa hasta tener el síntoma exacto o una corrección de xsdk.
- **Ruta principal:** usar en la consola el Blue360 v3.4.0 oficial (compilado con el XDK y probado en hardware) y
  proponer las mejoras al repo original como Pull Request, para que sebastian09781 (que sí tiene el XDK) las compile
  y publique. Rama lista: `pr/novedades-actualizaciones` (pantalla de novedades, manifiesto v2, canal beta, recuperación,
  release.py), adaptada a su repo, su clave y su servidor. `update_manifest.c` y `ui_whatsnew.c` compilan sin avisos
  con MSVC `/W4 /WX` (Visual Studio 2026 Build Tools del PC de RFC12) y sus pruebas pasan con MSVC.

## Compilar sin el XDK: port a xsdk (en pausa)
El XDK de Microsoft no se puede conseguir legalmente, así que el camino es **xsdk** (libre, MIT). Ver `xsdk/README.md`.
- **PC de RFC12:** WSL 2 + Debian 13 instalados; repo en `/root/Blue360-Ultimate` dentro de WSL; toolchain de xsdk en `/root/xsdk-gcc`.
- **`xsdk/prueba_plugin`:** plugin mínimo para comprobar en la consola que xsdk genera plugins que DashLaunch carga.
- **`xsdk/port`:** capa de compatibilidad (xtl.h, intrínsecas, xapi sobre el kernel, puente DllMain, 25 imports).
  Los 66 fuentes del plugin compilan con GCC PowerPC y los símbolos están cubiertos.
- **Pendiente:** enlazar `bt360.xex` con el GCC de xsdk, probar el plugin de prueba en consola y después el plugin
  completo. El Manager (D3D9) aún no está portado: usar el del Release original mientras tanto.

## Qué se verificó y cómo
| Cosa | Resultado | Cómo |
|---|---|---|
| Analizador del manifiesto v2 | ✅ | `tools/hosttest/test_update_manifest.c`: pruebas fijas + 200 000 entradas aleatorias con ASan/UBSan |
| Firma Python → verificación BearSSL (mismo código que la consola) | ✅ | `tools/hosttest/test_signature.c`, incluido el control negativo (un bit cambiado se rechaza) |
| CHANGELOG → manifiesto → analizador C | ✅ | `tools/release.py preview` |
| Aspecto de la pantalla de novedades | ✅ en el PC | `tools/preview` con cairo (iconos y logo son marcadores) |
| `ui_whatsnew.c` y `update_manifest.c` sin advertencias | ✅ con gcc `-std=c89 -pedantic -Wall -Wextra -Wconversion` | Con cabeceras simuladas del XDK |
| Partes nuevas de `updater.c` y `main.c` | ✅ sin errores de sintaxis en las zonas nuevas | gcc con cabeceras simuladas |
| **Compilación con el XDK (`/W4 /WX`)** | ❌ **No hecha** | No hay XDK en el entorno de esta sesión |
| **Prueba en consola** | ❌ **No hecha** | — |

## Último commit funcional verificado en consola
v3.4.0 del repo original (`b2218e5`), según su autor. Nada de Blue360 Ultimate se ha ejecutado aún en una Xbox.

## Próxima tarea (en orden) — camino xsdk
1. En la consola: probar `xsdk/build/blue360_xsdk_prueba.xex` (pasos en `xsdk/README.md`).
2. Si funciona: probar `xsdk/build/bt360.xex` (plugin completo) con un mando y anotar el resultado en `docs/PRUEBAS.md`.
3. Portar el Manager a la API gráfica de xsdk (`gpu.h`).

## Próxima tarea (camino XDK, si algún día hay una copia legítima)
1. En Windows con XDK: compilar `main` (`build.bat` y `manager\build_manager.bat`) y corregir cualquier advertencia de MSVC.
2. `python tools/sign_release.py keygen`, commit de `manager/update_pubkey.h`, recompilar e instalar a mano en la consola.
3. Publicar una beta de prueba (`canal: beta` en el CHANGELOG, `python tools/release.py`) y comprobar en la consola:
   aviso → Novedades → actualizar → reinicio → "Lo nuevo".
4. Probar la rama `fix/h1-envio-diferido` (procedimiento en `docs/AUDITORIA.md` §3.1).

## Riesgos conocidos
- H1 con mando activo: sigue congelando en `main` (aviso en el CHANGELOG).
- Las consolas con Blue360 original no migran solas a este fork (otra clave de firma). Es lo correcto.
- El código nuevo de UI no se ha visto en un televisor real (zona segura, legibilidad en 480p).

## Intervenciones manuales necesarias
- Crear la clave de firma y guardar una copia de seguridad.
- Compilar con el XDK y copiar por FTP la primera vez.
- Probar en hardware y anotar los resultados en `docs/PRUEBAS.md`.
