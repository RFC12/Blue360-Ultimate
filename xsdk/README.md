# Compilar Blue360 sin el XDK de Microsoft (xsdk)

[xsdk](https://github.com/xenosworks/xsdk) (MIT) es un SDK libre para Xbox 360, escrito desde cero. Genera `.xex`
que el cargador retail acepta, incluidos **plugins** que DashLaunch carga desde `launch.ini`. No usa nada del XDK:
enlaza las funciones del kernel y de XAM por ordinal.

> **Estado (13 dic 2026):** el plugin completo **compila y enlaza** con xsdk en el PC, pero **nada se ha ejecutado aún en una consola**. Guía de prueba: [`PRUEBA_EN_CONSOLA.md`](PRUEBA_EN_CONSOLA.md).
> El propio xsdk marca su soporte de plugins como "sin verificar hasta el hito 69, paso 4". Por eso el primer paso
> es el plugin de prueba.

## Qué hay aquí

| Archivo | Qué es |
|---|---|
| `setup_wsl.sh` | Instala dependencias, clona xsdk (commit fijado) y compila su GCC 15 para PowerPC (~20-60 min la primera vez) |
| `prueba_plugin/` | Plugin mínimo: log en `Hdd1:\blue360_xsdk_prueba.log` + aviso en pantalla. Sirve para comprobar xsdk en TU consola |
| `port/include/xtl.h` | Sustituto del `xtl.h` del XDK: tipos Win32/XInput con la misma disposición de memoria |
| `port/include/ppcintrinsics.h` | `__lwsync`, `__emit`, `__dcbst`… en ensamblador GCC |
| `port/xapi_compat.c` | `GetTickCount`, `Sleep`, `FindFirstFileA`, `XSetThreadProcessor`… sobre exports del kernel |
| `port/plugin_entry.c` | Puente entre la entrada de plugin de xsdk y el `DllMain` de Blue360 |
| `port/imports_blue360.txt` | 25 exports del kernel que xsdk no trae (Usbd*, DPC, spinlocks…), con ordinales de Xenia |
| `port/check_float.py` | Bloquea la coma flotante salvo en audio, Guía y MP3 (ver abajo) |
| `Makefile` | `make prueba` (plugin de prueba), `make blue360` (`bt360.xex` completo), `make objetos` (solo compilar) |

## Pasos

```sh
# En WSL Debian, dentro del repo (p. ej. cd /mnt/c/Users/<tu usuario>/Documents/GitHub/Blue360-Ultimate)
bash xsdk/setup_wsl.sh          # solo la primera vez
make -C xsdk prueba             # -> xsdk/build/blue360_xsdk_prueba.xex
make -C xsdk blue360            # -> xsdk/build/bt360.xex  (el plugin real, todavía experimental)
```

### Probar el plugin de prueba en la consola (RGH + DashLaunch)

1. Copia `blue360_xsdk_prueba.xex` a `Hdd1:\` por FTP.
2. En `launch.ini` (haz copia antes), en `[Plugins]`, añade una línea libre: `plugin5 = Hdd:\blue360_xsdk_prueba.xex`.
   **Quita o comenta la línea de `bt360.xex`** mientras pruebas, para no mezclar dos plugins de Blue360.
3. Reinicia. A los ~15 s debe salir el aviso «Blue360 xsdk: plugin de prueba OK».
4. Abre un juego y vuelve a Aurora. Después revisa `Hdd1:\blue360_xsdk_prueba.log`: los "latidos" deben seguir
   apareciendo cada 10 s. Eso confirma que el plugin sobrevive a los cambios de título.
5. Para descargarlo sin tocar `launch.ini`: crea `Hdd1:\blue360_xsdk_parar.txt`.

Si la consola no arranca, quita la línea del plugin de `launch.ini` (ver `docs/RECOVERY.md`).

## Decisiones del port (y por qué)

- **No se cambia la lógica de `src/`.** El port es una capa de compatibilidad. El único cambio en el código original
  es que `third_party/btstack/src/hci.c` usa `BLUE360_EXTERN_C` en lugar de `extern "C"`: el XDK compilaba BTstack
  como C++ y GCC lo compila como C.
- **Coma flotante.** xsdk prohíbe la coma flotante en plugins, porque el kernel puede ejecutar código de un plugin
  dentro de una DPC, que no guarda los registros de coma flotante. Blue360 ya la usaba con el XDK en tres sitios, y
  se mantienen tal cual (`-mhard-float`):
  - `bt360_audio.c`: el kernel entrega el audio en `float` y se mezcla de 5.1 a estéreo;
  - `bt360_guide.c`: XUI recibe `float` en registros de coma flotante, así que es obligatorio por ABI;
  - `minimp3`: el hilo de música.

  Todo lo demás se compila con `-msoft-float`, y `check_float.py` falla si aparece coma flotante fuera de esas
  funciones. **Riesgo:** si el callback de audio (MEC) se ejecutara en una DPC, compartiría el riesgo que ya tenía
  el build del XDK. Hay que comprobarlo en hardware.
- **Base de carga** `0x91430000`, dentro del hueco libre del kernel 17559 (`0x91429000-0x91680000`, según xsdk).
  El plugin completo ocupa ~1 MB (texto ~626 KB + bss ~376 KB, medido con GCC 14 cruzado). El límite comprobado es
  `0x91580000`, donde empieza el módulo exFAT de xsdk.
- **El Manager (`default.xex`) todavía no está portado:** usa D3D9, XAudio2 y XNet. Mientras tanto, el Manager se
  puede seguir usando del Release original. Portar `ui_d3d9.c` al `gpu.h` de xsdk es la siguiente fase.

## Qué se ha verificado (en el entorno de desarrollo, no en consola)

| Comprobación | Resultado |
|---|---|
| Los 66 fuentes del plugin (Blue360 + BTstack + SBC + minimp3 + port) compilan con GCC 14 PowerPC big-endian | ✅ |
| Todos los símbolos externos están cubiertos por los imports de xsdk + `imports_blue360.txt` + libc/libgcc | ✅ |
| Los 63 objetos sin coma flotante no contienen instrucciones de coma flotante ni VMX | ✅ |
| Los ordinales de `imports_blue360.txt` coinciden con los que el código ya usaba con el XDK (486, 401, 656…) | ✅ |
| Enlace y `.xex` con el toolchain de xsdk (GCC 15) en el PC de RFC12 | ✅ `bt360.xex` 600 KB, imagen 0x91430000-0x91520F30, 2 avisos (trigraphs), 0 símbolos sin resolver; 1081 instrucciones de coma flotante, todas en audio/Guía/MP3 |
| Plugin de prueba con xsdk | ✅ 16 KB, sin coma flotante |
| Arranque en consola | ⏳ |
