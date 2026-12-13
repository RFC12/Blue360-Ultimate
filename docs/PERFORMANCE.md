# Rendimiento

Todavía no hay mediciones registradas para Blue360 Ultimate. Nada de lo que sigue es un resultado: es el plan para medir.

| Métrica | Cómo medirla | Estado |
|---|---|---|
| Memoria del plugin | Mapa del `.xex` + `MmQueryStatistics` antes y después de cargar | Por medir |
| Latencia de mando (BT → XInput) | Marca de tiempo en `publish_state` frente a la lectura de XAM (`Hook_XInputdReadState`) | Por medir |
| Coste del manifiesto v2 en el Manager | 16 KB de búfer estático + unos 15 KB de `UPD_MANIFEST` (dos copias) + unos 15 KB de copia en la UI | Calculado, no medido |
| Coste de CPU del SBC | Ciclos por trama con `__mftb` | Por medir |

Las mediciones se guardan en la tabla `benchmarks` de `research/knowledge.db` (añadirlas a `research/seed/`).
