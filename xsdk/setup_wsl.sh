#!/bin/bash
# Prepara WSL Debian para compilar Blue360 Ultimate con xsdk (sin el XDK de Microsoft).
# Uso, desde la raiz del repo dentro de WSL:  bash xsdk/setup_wsl.sh
# Tarda: dependencias ~2 min, compilador GCC 15 para PowerPC ~20-60 min (solo la primera vez).
set -eu
XSDK_REPO=https://github.com/xenosworks/xsdk
XSDK_COMMIT=9e6de98f6b5d737bce0fecd2864edae94bdd2637   # version probada al preparar esto (16 nov 2026)
XSDK_DIR="${XSDK_DIR:-$HOME/xsdk}"

# Como root (WSL recien instalado) no hace falta sudo
if [ "$(id -u)" = "0" ]; then SUDO=""; else SUDO="sudo"; fi

echo "== Dependencias (apt)"
$SUDO apt-get update -qq
$SUDO apt-get install -y -qq build-essential git curl xz-utils bzip2 texinfo bison flex patch \
	libgmp-dev libmpfr-dev libmpc-dev libisl-dev zlib1g-dev python3 cmake ninja-build make

echo "== xsdk en $XSDK_DIR"
if [ ! -d "$XSDK_DIR/.git" ]; then
	git clone "$XSDK_REPO" "$XSDK_DIR"
fi
git -C "$XSDK_DIR" fetch -q origin
git -C "$XSDK_DIR" checkout -q "$XSDK_COMMIT"

if [ ! -x "$HOME/xsdk-gcc/bin/powerpc-xsdk-elf-gcc" ]; then
	echo "== Compilando GCC + binutils + newlib para powerpc-xsdk-elf (la primera vez tarda)"
	( cd "$XSDK_DIR" && bash tools/toolchain/build.sh )
fi
"$HOME/xsdk-gcc/bin/powerpc-xsdk-elf-gcc" --version | head -1

echo "== Biblioteca de xsdk (libxsdk_plugin.a)"
make -C "$XSDK_DIR" -j"$(nproc)" build/libxsdk_plugin.a

echo "Listo. Ahora: make -C xsdk prueba"
