# Compilar

## Consola (Windows + Microsoft Xbox 360 SDK/XDK obtenido legítimamente)
```bat
build.bat                      :: plugin  -> build\bt360.xex
manager\build_manager.bat      :: Manager -> build\bt360_manager.xex
```
El XDK no se incluye ni se publica. Las rutas están al principio de los `.bat` (`XEDK=C:\Program Files (x86)\Microsoft Xbox 360 SDK`).

Archivos nuevos que compila `build_manager.bat`: `manager/update_manifest.c` y `manager/ui_whatsnew.c`.

Para la primera instalación, copia por FTP:
- `build\bt360.xex` a `Hdd1:\bt360.xex`;
- `build\bt360_manager.xex` a `Hdd1:\Apps\Blue360\default.xex`.

Guarda antes una copia del `.xex` anterior.

## PC (pruebas, herramientas)
```sh
pip install cryptography          # firmar
make -C tools/hosttest            # pruebas C (gcc o clang)
sh tools/preview/build.sh         # vista previa (necesita cairo y freetype)
```
