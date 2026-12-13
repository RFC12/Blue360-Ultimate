# Probar en la Xbox 360 los plugins compilados con xsdk

Son los primeros `.xex` de Blue360 compilados **sin el XDK de Microsoft**. Nunca se han ejecutado en una consola.
Pruébalos en este orden y no pases al paso B si el paso A falla.

**Antes de empezar:**
- Ten FTP a la consola funcionando (Aurora o DashLaunch).
- Guarda una copia de `launch.ini` y de tu `bt360.xex` actual en el PC.
- Si algo congela la consola al arrancar, quita la línea del plugin de `launch.ini` editándolo desde el PC (está en la
  memoria USB o en el disco) o renombra el `.xex` (ver `docs/RECOVERY.md`).

## A. Plugin de prueba (`blue360_xsdk_prueba.xex`, 16 KB)

No toca USB, Bluetooth ni mandos. Solo comprueba que xsdk genera un plugin que DashLaunch carga y mantiene vivo.

1. Copia `blue360_xsdk_prueba.xex` a `Hdd1:\` por FTP.
2. En `launch.ini`, sección `[Plugins]`:
   - **comenta** la línea de `bt360.xex` (pon `;` delante);
   - añade en un número libre `pluginN = Hdd:\blue360_xsdk_prueba.xex`.
3. Reinicia la consola.

Qué debería pasar:

| # | Comprobación | Resultado esperado |
|---|---|---|
| A1 | Arranca normal hasta Aurora o el dashboard | Sin congelamientos |
| A2 | A los ~15 s | Aviso en pantalla: «Blue360 xsdk: plugin de prueba OK» |
| A3 | Abre un juego, juega 1 min, vuelve a Aurora | Todo normal |
| A4 | Descarga `Hdd1:\blue360_xsdk_prueba.log` | Una línea "cargado" y "latido N" cada 10 s, también durante el juego |
| A5 | Crea `Hdd1:\blue360_xsdk_parar.txt` (archivo vacío) y espera 10 s | En el log: "el plugin se descarga". La consola sigue bien |

Si A1 a A5 salen bien, **xsdk funciona en tu consola para plugins**. Borra `blue360_xsdk_parar.txt` y quita la línea
de prueba de `launch.ini`.

## B. Blue360 completo compilado con xsdk (`bt360.xex`, 600 KB) — experimental

Es el mismo código de Blue360 v3.4.0 + Ultimate, compilado con GCC. Usa tu Manager actual (el del Release original).

1. Renombra tu `Hdd1:\bt360.xex` a `bt360_xdk.xex` (respaldo) y copia este `bt360.xex` en su lugar.
2. Deja `launch.ini` como estaba originalmente (con la línea de `bt360.xex` activa).
3. Reinicia **sin mandos Bluetooth encendidos** y con el adaptador conectado.

| # | Comprobación | Resultado esperado |
|---|---|---|
| B1 | Arranca hasta Aurora | Sin congelamientos |
| B2 | Abre el Manager de Blue360 | "Bluetooth listo" (el Manager ve el plugin) |
| B3 | Conecta un mando que ya funcionara antes | Conecta, se le asigna un jugador y los botones responden en el probador |
| B4 | Juega 5 min con ese mando | Sin cortes ni botones pegados |
| B5 | Audífonos Bluetooth (si tienes) | Se oye el juego |
| B6 | Música MP3 desde el Manager | Suena (usa la parte con coma flotante: vigila que no haya fallos) |

Si algo falla: vuelve a poner `bt360_xdk.xex` como `bt360.xex` y envíame el log `Hdd1:\bt360_*.log` y lo que viste.
**No saques el adaptador con un mando conectado** (H1: pasa también con el build original).

## Huellas SHA-256 de esta compilación (13 dic 2026)

| Archivo | SHA-256 |
|---|---|
| `blue360_xsdk_prueba.xex` | `46C5010C62BCC32AC87460B305B9D3177A235A1FA2B10ABBDB5F7DD2B954CEE2` |
| `bt360.xex` | `B2C6753D1F83B2B208F547488EB1F60344F57948F89E787D71272A806CA16486` |
