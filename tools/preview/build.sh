#!/bin/sh
# Vista previa de la pantalla de novedades en el PC (Linux/macOS/WSL; necesita gcc, cairo y freetype).
# Uso: sh tools/preview/build.sh [version]   -> build/preview/*.png con las notas de esa version del CHANGELOG
set -e
cd "$(dirname "$0")/../.."
VER="${1:-$(python3 -c "import sys; sys.path.insert(0,'tools'); import changelog; print(changelog.parse()[0][0]['version'])")}"
mkdir -p build/preview
python3 tools/changelog.py manifest "$VER" > build/preview/update2.txt
gcc -std=c99 -O1 -Wall -Itools/preview -Imanager tools/preview/preview_whatsnew.c manager/ui_whatsnew.c \
    manager/update_manifest.c $(pkg-config --cflags --libs cairo freetype2) -o build/preview/preview
./build/preview/preview build/preview/update2.txt tools/fonts build/preview
