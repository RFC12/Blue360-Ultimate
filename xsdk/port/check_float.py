#!/usr/bin/env python3
"""Como xsdk/tools/check_plugin.py, pero permite coma flotante en las funciones de los objetos que la necesitan.

El plugin de Blue360 ya usaba coma flotante con el XDK en tres sitios, y se mantienen igual:
  - src/bt360_audio.c: la mezcla 5.1 -> estereo del audio que entrega el kernel en float (callback MEC);
  - src/bt360_guide.c: XAM/XUI recibe float en registros de coma flotante (ABI), no se puede evitar;
  - third_party/minimp3: decodificador MP3 del hilo de musica.
Todo lo demas se compila con -msoft-float y no puede tener ninguna instruccion de coma flotante; VMX no se permite
en ningun sitio.

Uso: objdump -d plugin.elf | check_float.py funciones_permitidas.txt
"""
import re
import sys

FLOAT = re.compile(r"(f[a-z]+|lf[a-z]+|stf[a-z]+|m[ft]fs[a-z0-9]*|mcrfs)\.?")
VECTOR = re.compile(r"(v[a-z0-9]+|lv[a-z0-9]+|stv[a-z0-9]+|m[ft]vscr|dss[a-z]*|dst[a-z]*)\.?")
FUNCTION = re.compile(r"^[0-9a-f]+ <(.+)>:$")
INSTRUCTION = re.compile(r"^\s*([0-9a-f]+):\t(?:[0-9a-f]{2} ){4}\t(\S+)\s*(.*)$")


def main():
    allowed = set(open(sys.argv[1]).read().split()) if len(sys.argv) > 1 else set()
    function, count, bad, fp_ok = None, 0, [], 0
    for line in sys.stdin:
        line = line.rstrip("\n")
        m = FUNCTION.match(line)
        if m:
            function = m.group(1)
            continue
        m = INSTRUCTION.match(line)
        if not m:
            continue
        count += 1
        op = m.group(2)
        if VECTOR.fullmatch(op):
            bad.append(f"{function}: {m.group(1)}: {op} {m.group(3)} (VMX)")
        elif FLOAT.fullmatch(op):
            if function in allowed:
                fp_ok += 1
            else:
                bad.append(f"{function}: {m.group(1)}: {op} {m.group(3)}")
    if not count:
        sys.exit("check_float: no se leyo ninguna instruccion; pasa la salida de objdump -d")
    for b in bad:
        print("check_float:", b)
    if bad:
        sys.exit(f"check_float: {len(bad)} instrucciones de coma flotante o VMX fuera de las funciones permitidas")
    print(f"check_float: {count} instrucciones; {fp_ok} de coma flotante, todas en audio/guia/MP3 (permitidas)")


if __name__ == "__main__":
    main()
