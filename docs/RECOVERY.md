# Recuperación

| Situación | Qué hacer |
|---|---|
| La consola se congela al arrancar con el plugin | Quita la línea `plugin = ...bt360.xex` de `launch.ini`: por FTP si llegas a conectar, o editando la memoria USB o el disco desde un PC (`launch.ini` puede estar en Usb0-2 o Hdd1). Renombrar `bt360.xex` también lo desactiva |
| Actualización cortada (apagón) | Abre el Manager: `Upd_RecoverInterrupted` restaura el `.bak`. Si el Manager no abre, copia por FTP `Hdd1:\Apps\Blue360\default.xex.bak` a `default.xex` |
| Quieres volver a la versión anterior | Los `.bak` de la última actualización están junto a cada `.xex`. O descarga el zip de un Release anterior |
| Adaptador colgado tras un congelamiento | Desde v3.3.0 se reinicia solo a los 15 s. Si no, sácalo y vuelve a meterlo |
| `launch.ini` dañado | El instalador deja `launch.ini.bak` |
| Desactivar las comprobaciones de los guards XInputd (diagnóstico) | Crea `Hdd1:\bt360_noguard.txt` |
| Desactivar el canal beta | Borra `Hdd1:\blue360_beta.flag` |
