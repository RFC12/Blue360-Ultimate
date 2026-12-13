#!/bin/bash
# Resumen de la compilacion del plugin con xsdk: avisos de GCC por tipo, simbolos sin resolver y cabecera del .xex.
# Uso: bash xsdk/port/inspect_build.sh [log de make]
cd "$(dirname "$0")/.."
LOG="${1:-build/blue360_build.log}"
TC="${TOOLCHAIN:-$HOME/xsdk-gcc/bin/powerpc-xsdk-elf-}"
echo "avisos: $(grep -c 'warning:' "$LOG" 2>/dev/null)"
grep -oE 'warning: .*\[-W[a-z0-9=-]+\]' "$LOG" | sed -E 's/.*\[(-W[a-z0-9=-]+)\]/\1/' | sort | uniq -c | sort -rn | head -15
echo "--- avisos que suelen ser errores reales:"
grep -E 'implicit-function|incompatible-pointer|int-conversion|builtin-declaration|return-type|uninitialized' "$LOG" | head -15
echo "--- simbolos sin resolver en bt360.elf:"
"${TC}nm" -u build/bt360.elf | head
python3 -c "d=open('build/bt360.xex','rb').read(); print('xex:', d[:4], 'importa xboxkrnl.exe:', b'xboxkrnl.exe' in d, 'bytes:', len(d))"
