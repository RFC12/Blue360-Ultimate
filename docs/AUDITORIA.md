# Auditoría técnica inicial (fase 0) — Blue360 Ultimate

- **Fecha:** 13 dic 2026
- **Base auditada:** `sebastian09781/Blue360`, rama `main`, commit `b2218e5` (versión v3.4.0, 88 commits, 5 ramas).
- **Alcance:** revisión estática del código y de la documentación de pruebas del autor original.
- **No incluye** compilación con el XDK ni pruebas en una consola: el entorno de esta auditoría no tiene ni XDK ni Xbox 360.

Cada afirmación lleva su nivel de evidencia, con la misma escala que `research/kb.py`.

## 1. Resumen

Blue360 es un proyecto maduro y bien instrumentado. Ya tiene:
- trazas de diagnóstico en disco y espejo en vivo por XBDM;
- herramientas de ingeniería inversa propias (`tools/xbdm_dump.py`, `tools/ppcdis.py`);
- actualizador firmado;
- reinicio USB de adaptadores colgados;
- un registro de hallazgos riguroso en `docs/PRUEBAS.md`.

Lo más importante abierto es un congelamiento: **H1 con mando activo**, es decir, sacar el adaptador con un enlace Bluetooth en uso. Esta auditoría propone una hipótesis nueva y concreta para su causa (§3.1) y deja una corrección mínima en la rama `fix/h1-envio-diferido`, **sin validar en hardware**.

## 2. Arquitectura encontrada

| Componente | Archivos | Qué hace | Evidencia |
|---|---|---|---|
| Plugin (`bt360.xex`, DashLaunch) | `src/main.c` | Hilo de trabajo persistente en el núcleo 2 (hilo HW 4) que sobrevive a los cambios de título | Código |
| Transporte USB-HCI | `src/hci_transport_xb360.c` | Driver USBD propio: EP0 (comandos), INT IN (eventos), BULK IN/OUT (ACL). Completa transferencias en DPC dirigida a la CPU 2 | Código |
| Pila Bluetooth | `third_party/btstack`, `src/btstack_port_xb360.c` | BTstack: HID Classic, HOGP, A2DP/AVDTP, SBC | Código |
| Host de dispositivos | `src/bt360_host.c` (2958 líneas) | Descubrimiento, emparejado, reconexión, batería | Código |
| Entrada virtual | `src/bt360_xinput.c` | Detours de XInputdReadState (ord 486) y XAM 401/402/685; contexto virtual de clase 6; *guards* para 485/487/488/492/646; "Silent-Park" (no desligar de XAM) | Hardware |
| USB HID por cable | `src/bt360_usb_hid.c` | Mandos USB genéricos, DS3/DS4/DualSense/Switch Pro | Código |
| Análisis HID | `src/bt360_hid_parse.c` | Parsers por modelo + genérico por descriptor | Código + prueba en PC (`tools/hosttest`) |
| Audio | `src/bt360_audio.c`, `src/bt360_music.c` | Captura MEC del kernel (ord 800-802) → SBC → A2DP; reproductor MP3 (minimp3) | Código |
| Guía Xbox | `src/bt360_guide.c` | Inserción de escenas XUI en la Guía del dashboard 17559 | Código |
| IPC | `src/bt360_ipc.h` | ABI versionada (`BT360_IPC_ABI_VERSION 0x00020100`) entre plugin y Manager | Código |
| Manager (`default.xex`) | `manager/*.c` | UI D3D9 a 1280×720 virtual, instalador, actualizador (BearSSL + ECDSA) | Código |

Cosas que ya están bien hechas y conviene conservar:
- La DPC no bloqueante, nunca `KeCallAndWaitForDpcRoutine` (`hci_transport_xb360.c:993`).
- Los reintentos acotados en INT/BULK IN (máximo 8, y nunca ante `0xC0051011`).
- La cadena de cierre ordenada de los 4 endpoints en `RemoveDevice`.
- El reinicio USB "una vez por arranque".
- El ABI de IPC versionado.

## 3. Estabilidad: congelamientos

Estado según `docs/PRUEBAS.md` (evidencia: hardware real, logs citados ahí):

| Caso | Estado |
|---|---|
| H1 con slot aparcado (mando que se fue) | ✅ Resuelto: contexto virtual de clase 6 |
| H1 con mando activo | ❌ Abierto. Congela en menos de 250 ms, antes de cualquier callback, **incluso sin ligar el mando a XAM** |
| H2: mando USB con un mando BT ligado | 🛡️ Protegido (no se reclama el HID). Causa abierta dentro de USBD |
| CSR8510 colgado tras un congelamiento | ✅ Reinicio USB a los 15 s |

### 3.1 Hipótesis nueva para H1 con mando activo (evidencia: hipótesis técnica)

En `src/hci_transport_xb360.c`, los callbacks de **error** de envío vuelven a enviar en el acto, dentro del mismo callback y a DISPATCH_LEVEL:

```c
static VOID OnBulkOutComplete(PUSB_TRB Trb, NTSTATUS Status) {
    ...
    if (!NT_SUCCESS(Status) && Status != STATUS_CANCELLED) {
        BtLog_Printf("USB BULK OUT: Error status=0x%08lX", ...);   // y sigue:
    }
    if (!g_usb.removing && g_usb.attached && g_usb.ready) {
        ...
        PumpTxOnCpu2();        // <- envía el siguiente paquete también tras un error
    }
}
```

`OnControlComplete` hace lo mismo con `PumpTxOnCpu2()` en su rama de error.

Esta es la cadena sospechosa:
1. Al arrancar el adaptador, `g_usb.removing` sigue en `FALSE` hasta que USBD llama a `BtRemoveDevice`. Los logs muestran que eso nunca llega a ocurrir.
2. Si en ese intervalo USBD completa cada transferencia nueva **de forma síncrona y con error**, se forma la recursión `OnBulkOutComplete → PumpTxOnCpu2 → UsbdQueueAsyncTransfer → OnBulkOutComplete → …`. Esa recursión vacía la cola TX (16 + 16 paquetes) a DISPATCH_LEVEL, y además BTstack puede volver a llenarla.
3. Solo ocurre **con tráfico de salida**, es decir, con un enlace activo. Eso encaja con lo observado:
   - sin mandos, el ciclo es limpio;
   - con mando, se congela aunque no esté ligado a XAM (prueba E-0003);
   - se congela en menos de 250 ms, sin que llegue a escribirse ninguna línea.

Hay que contrastarla con un dato: la prueba E-0004 descartó "transferencias atascadas", pero esa prueba miraba otra cosa (transferencias que nunca se completan, no completadas con error en bucle).

**Qué no está comprobado:** que USBD complete de forma síncrona con error un dispositivo que se está retirando. Si no lo hace, la hipótesis cae.

**Corrección propuesta (rama `fix/h1-envio-diferido`, sin probar):**
- En los callbacks de error de BULK OUT y EP0, no volver a llamar a `PumpTxOnCpu2()` en línea. Basta con avisar al hilo de trabajo, que notifica a BTstack, y dejar que el siguiente envío pase por la DPC.
- Registrar solo los primeros errores, para que el log no se convierta en otra fuente de trabajo a DISPATCH.

En funcionamiento normal los errores son raros, así que el impacto en el rendimiento debería ser nulo. Hay que medirlo.

**Cómo probarla en la consola** (orden sugerido):
1. Activa la traza (`Hdd1:\bt360_h1trace.txt`), conecta un Xbox One por BLE y saca el adaptador. Compara con v3.4.0.
2. Repite 10 veces. Si se congela alguna, la hipótesis queda debilitada.
3. Repite con audífonos A2DP: mucho tráfico de salida, el caso que más debería beneficiarse.
4. Haz una prueba de regresión: 30 min de juego con mando BT + audio sin cortes (PRUEBAS 4.6 y 6.1).

### 3.2 Otros hallazgos menores (evidencia: análisis de código)

- `OnInterruptComplete`, rama de "reensamblador desbordado" (`hci_transport_xb360.c:498-503`): pone a cero también `bulkInErrCount`, con una sangría engañosa. No es dañino, pero confunde. Conviene limpiarlo en un commit aparte.
- `BtLog_Printf` se llama en las rutas de error a DISPATCH. Es seguro (anillo con spinlock), pero cada línea toma un spinlock global. Dentro de una tormenta de errores suma latencia.
- `bt360_host.c` (2958 líneas) y `manager/main.c` (3879 líneas) son monolíticos. Recomendación (sección 21 del prompt maestro): extraer módulos solo cuando haya pruebas que cubran el comportamiento, no antes.

## 4. Actualizaciones (hecho en esta entrega)

El actualizador original funciona, pero tenía tres limitaciones:
- apuntaba al repo de sebastian09781;
- las notas eran una línea de 512 bytes;
- no tenía canal beta, recuperación de instalaciones cortadas ni "lo nuevo tras actualizar".

Todo eso está resuelto en esta versión (ver `docs/ACTUALIZACIONES.md`). Es retrocompatible: se siguen publicando `update.txt` y `update.sig` (v1).

## 5. Funcionalidades: documentadas, implementadas y verificadas

| Función | ¿Documentada? | ¿Implementada? | ¿Verificada en hardware? |
|---|---|---|---|
| Mandos Xbox One/Series BLE | Sí | Sí | Sí (PRUEBAS 2.1, 2.7) |
| DS3/DS4/DualSense/Switch Pro | Sí | Sí (parsers dedicados) | No consta en PRUEBAS |
| Mando USB genérico | Sí | Sí | Sí, con la limitación H2 |
| Audio A2DP | Sí | Sí | Sin resultados en PRUEBAS sección 4 |
| Reproductor MP3 | Sí (`docs/MUSICA.md`) | Sí | No consta |
| Guía Xbox (17559) | Sí | Sí | No consta en PRUEBAS |
| Micrófono / HFP | No | No | — |
| Códecs AAC/aptX/LDAC | No | No | — |

"No consta" significa que puede funcionar, pero no hay registro. La matriz completa de mandos y adaptadores está en `docs/COMPATIBILITY.md`, generada desde `devices/`.

## 6. Dependencias y licencias

Inventario en `research/seed/dependencies.json` y en `docs/LICENSES.md`. Lo crítico:
- **BTstack solo permite uso personal y no comercial.** Blue360 Ultimate no puede venderse.
- El código heredado de BT360 no tiene licencia explícita: no se relicencia.

## 7. Riesgos

1. Todo cambio en el plugin se ejecuta en modo kernel. Un error congela la consola: **probar siempre con FTP/XBDM a mano y un respaldo del `.xex` anterior**.
2. La rama de H1 cambia el flujo de TX. Puede causar regresiones de latencia de audio: medirlo antes de integrarla.
3. La clave de firma es nueva (tuya). Las consolas con el Blue360 original **no** recibirán actualizaciones de este fork, y eso es lo correcto. Para pasar a Ultimate hay que instalarlo a mano una vez.

## 8. Próximos pasos recomendados

1. Compilar la referencia sin cambios (v3.4.0) y guardar el `.xex` como respaldo.
2. Compilar `main` de este repo y probar la pantalla de novedades con un Release beta de prueba.
3. Probar la rama `fix/h1-envio-diferido` siguiendo §3.1.
4. Completar las secciones 2 a 6 de `docs/PRUEBAS.md` con los mandos y audífonos que tengas.
